#!/usr/bin/env python3
"""Measure the native map with an isolated loopback vector tile server."""
import argparse
import json
import os
from pathlib import Path
import platform
import re
import subprocess
import sys
import tempfile
import threading
import time

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'tests/maps'))
from workspace_test import Fixture

WORKLOADS = ('baseline', 'map', 'telemetry', 'video', 'record', 'offline', 'navigation')
THERMAL = sorted(Path('/sys/class/thermal').glob('thermal_zone*/temp'))
GPU = sorted(Path('/sys/class/drm').glob('card*/device/gpu_busy_percent'))


def sample_sensors(sensors, peaks, scale):
    for path in sensors:
        try:
            value = int(path.read_text()) / scale
        except (OSError, ValueError):
            continue
        name = str(path)
        peaks[name] = max(value, peaks.get(name, value))


def counters(pid):
    proc = Path('/proc') / str(pid)
    fields = (proc / 'stat').read_text().rsplit(')', 1)[1].split()
    try:
        io = dict(line.split(': ') for line in (proc / 'io').read_text().splitlines())
    except PermissionError:
        io = {}
    memory = (proc / 'status').read_text()
    peak = re.search(r'VmHWM:\s+(\d+)', memory)
    if not peak:
        raise ProcessLookupError(pid)
    return (int(fields[11]) + int(fields[12]), int(peak[1]),
            int(io['write_bytes']) if 'write_bytes' in io else None,
            int(io['read_bytes']) if 'read_bytes' in io else None)


def run(binary, workload, profile, server, root, seconds):
    env = dict(os.environ, GCS_MAP_STYLE_URL=server.base + '/style',
               GCS_MAP_PROFILE=profile, GCS_MAP_WORKLOAD=workload,
               GCS_MAP_BENCH_SECONDS=str(seconds),
               GCS_MAP_STORAGE='cache', GCS_MAP_OFFLINE=str(int(workload == 'offline')),
               XDG_CONFIG_HOME=str(root/'config'), XDG_CACHE_HOME=str(root/'cache'),
               XDG_DATA_HOME=str(root/'data'))
    before = (server.styles, server.tiles, server.heads)
    start = time.monotonic()
    samples = []
    temperatures, gpu_busy = {}, {}
    next_sensor = start
    rss_times, resident = [], []
    with tempfile.TemporaryFile(mode='w+') as output:
        child = subprocess.Popen([str(binary), 'benchmark'], env=env,
                                 stdout=output, stderr=subprocess.STDOUT)
        try:
            while child.poll() is None:
                if time.monotonic()-start > seconds + 40:
                    raise TimeoutError(f'{profile}/{workload}')
                try:
                    samples.append((time.monotonic(), *counters(child.pid)))
                except (FileNotFoundError, ProcessLookupError, PermissionError):
                    break
                if time.monotonic() >= next_sensor:
                    if workload == 'soak':
                        try:
                            status = (Path('/proc') / str(child.pid) / 'status').read_text()
                            reading = re.search(r'VmRSS:\s+(\d+)', status)
                            if reading:
                                rss_times.append(round(time.monotonic()-start, 2))
                                resident.append(int(reading[1]))
                        except OSError:
                            pass
                    sample_sensors(THERMAL, temperatures, 1000)
                    sample_sensors(GPU, gpu_busy, 1)
                    next_sensor = time.monotonic() + 1
                time.sleep(.1)
            child.wait(timeout=3)
        finally:
            if child.poll() is None:
                child.kill()
                child.wait()
        output.seek(0)
        log = output.read()
    match = re.search(r'MAP06 (\{.*\})', log)
    capture_failure = re.search(r'Actual\s+\(video.recordingState\(\).phase\): (\d+)', log)
    if not match or (child.returncode and not capture_failure):
        raise RuntimeError(log)
    result = json.loads(match[1])
    first, last = samples[0], samples[-1]
    renderer = re.search(r'GPU Identifier: ([^"\n]+)', log)
    result.update(profile=profile, workload=workload,
                  renderer=renderer[1].strip() if renderer else None,
                  sampled_process_seconds=round(last[0]-first[0],2),
                  thermal_peak_c=temperatures, gpu_peak_pct=gpu_busy,
                  recording=('failed phase ' + capture_failure[1] if capture_failure
                             else result.get('capture_phase', 'saved')
                             if workload in ('baseline', 'record', 'soak') else None),
                  process_cpu_pct=round(100*(last[1]-first[1]) /
                                        (os.sysconf('SC_CLK_TCK')*(last[0]-first[0])), 1),
                  peak_rss_kib=max(sample[2] for sample in samples),
                  write_bytes=last[3]-first[3] if None not in (last[3], first[3]) else None,
                  read_bytes=last[4]-first[4] if None not in (last[4], first[4]) else None,
                  requests=[a-b for a, b in zip((server.styles, server.tiles, server.heads), before)])
    if workload == 'soak':
        # Sample present RSS separately from the peak, to detect drift after warmup.
        result['rss_samples'] = list(zip(rss_times, resident))
    if workload == 'offline' and any(result['requests']):
        raise RuntimeError('Cache-only run contacted the server')
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('binary', type=lambda p: Path(p).resolve())
    parser.add_argument('--profile', action='append', choices=('efficiency', 'balanced', 'high-performance'))
    parser.add_argument('--workload', action='append', choices=(*WORKLOADS, 'soak'))
    parser.add_argument('--seconds', type=int, default=6)
    args = parser.parse_args()
    if not 1 <= args.seconds <= 300:
        parser.error('--seconds must be between 1 and 300')
    with tempfile.TemporaryDirectory() as directory, Fixture() as server:
        root = Path(directory)
        server.mode = 'offline'
        server.restored = root / 'flag'
        threading.Thread(target=server.serve_forever, daemon=True).start()
        try:
            print(json.dumps({'host': platform.platform(), 'cpu_count': os.cpu_count(),
                              'thermal_sensors': list(map(str, THERMAL)),
                              'dri': sorted(map(str, Path('/dev/dri').glob('*')))}), flush=True)
            for profile in args.profile or ['balanced']:
                for workload in args.workload or WORKLOADS:
                    state = root / profile / workload
                    if workload == 'offline':
                        run(args.binary, 'map', profile, server, state, 6)
                    print(json.dumps(run(args.binary, workload, profile, server, state, args.seconds)), flush=True)
        finally:
            server.shutdown()


if __name__ == '__main__':
    main()
