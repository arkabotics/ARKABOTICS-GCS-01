"""Exercise the actual Qt application and probe on disposable loopback streams."""
import json
import os
from pathlib import Path
import socket
import subprocess
import sys
import tempfile

from rtsp_fixture import Server, fixture


def check(condition, message):
    if not condition:
        raise RuntimeError(message)


def probe(executable, url, root, record=False, empty_registry=False):
    env = os.environ.copy()
    if empty_registry:
        env.update(GST_PLUGIN_PATH='', GST_PLUGIN_SYSTEM_PATH='', GST_PLUGIN_PATH_1_0='',
                   GST_PLUGIN_SYSTEM_PATH_1_0='', GST_REGISTRY=str(root / 'empty.bin'))
    args = [executable, '--rtsp', url, '--duration-ms', '4200']
    if record:
        args.extend(['--record-ms', '2800', '--record-dir', root, '--record-format', 'webm-vp8'])
    p = subprocess.run(args, capture_output=True, timeout=30, env=env)
    check(url.encode() not in p.stdout + p.stderr, 'Endpoint leaked')
    r = json.loads(p.stdout)
    print(p.returncode, r, flush=True)
    check(not r['overdue'] and not r['cleanupFailed'], 'Shutdown missed')
    return p.returncode, r


def main(app, executable, root):
    frames = fixture()
    with Server(frames) as server:
        subprocess.run([app, '--video-rtsp', server.url, '--video-dir', root,
                        '--media-smoke-test'], timeout=20, check=True)
    with socket.socket() as reserved:
        reserved.bind(('127.0.0.1', 0))
        url = 'rtsp://127.0.0.1:%d/offline' % reserved.getsockname()[1]
        code, r = probe(executable, url, root)
        check(code == 1 and r['phase'] == 'unavailable' and r['id'] == 3 and not r['textures'],
              'Expected three bounded attempts with no picture')
        code, r = probe(executable, url, root, empty_registry=True)
        check(code == 1 and r['error'] == 'missing-plugin' and r['id'] == 1, 'Plugin rejection')
    for mode in ('normal', 'unsupported', 'cut', 'gap', 'stale'):
        folder = root / mode
        folder.mkdir()
        with Server(frames, mode) as server:
            code, r = probe(executable, server.url, folder, True)
        trace = [e['phase'] for e in r['transitions']]
        files = list(folder.glob('*.webm'))
        capture = r['recording']
        if mode == 'unsupported':
            check(code == 1 and r['phase'] == 'unsupported' and not r['textures']
                  and not files and server.connections == 1, mode)
            continue
        check(r.get('format', {}).get('decoder') == 'openh264dec' and r['textures'] and r['durationReached']
              and r['source'] == 'rtsp' and r['captureAgeMs'] is None, mode)
        if mode == 'normal':
            check(code == 0 and len(files) == 1 and capture['phase'] == 'saved'
                  and capture['libraryNotifications'] == 1 and capture['frames'] >= 81
                  and r['id'] == 1 and not list(folder.glob('*.partial')), mode)
            decoded = subprocess.run(['ffprobe', '-v', 'error', '-count_frames', '-select_streams',
                                      'v:0', '-show_entries', 'stream=nb_read_frames', '-of',
                                      'csv=p=0', files[0]], capture_output=True, check=True, timeout=20)
            check(not decoded.stderr and int(decoded.stdout) == capture['frames'], 'Readback')
        else:
            check(code == 1 and capture['phase'] == 'incomplete'
                  and capture['error'] == 'source-interrupted' and not files
                  and not capture['libraryNotifications'], mode)
            if mode == 'stale':
                check('stalled' in trace and trace.count('running') >= 2, mode)
            else:
                check('reconnecting' in trace and trace.count('running') >= 2
                      and capture['sourceSession'] < r['id'], mode)


if __name__ == '__main__':
    with tempfile.TemporaryDirectory() as temp:
        os.environ.update(HOME=temp, XDG_CONFIG_HOME=temp, XDG_DATA_HOME=temp, XDG_CACHE_HOME=temp)
        main(sys.argv[1], sys.argv[2], Path(temp))
