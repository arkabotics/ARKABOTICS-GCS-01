# Loopback RTSP controls

See the [M17 report](../../../docs/M17_VERIFICATION.md) for scope, results and failed runs. These are receiver-only measurements. The generator runs in the parent process on the same VM and competes for CPU. No aircraft or external media server is used. Only run against a local disposable directory. Activate a Qt 6.8 kit, GStreamer plugins, Python 3.10+, FFmpeg with libx264 and FFprobe. Run from the checkout root after the media build. Do not run compilers or parallel workloads during measurement.

```bash
export E=$(mktemp -d)
export HOME="$E" TMPDIR="$E" XDG_CONFIG_HOME="$E/config" XDG_DATA_HOME="$E/data"
export XDG_RUNTIME_DIR="$E" XDG_CACHE_HOME="$E/cache" GST_REGISTRY="$E/registry.bin"
export QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=software PYTHONDONTWRITEBYTECODE=1
build/media/bin/gcs_media_probe --capabilities
ctest --preset media -R '^media.rtsp$' -V
python3 benchmarks/scripts/network.py build/media/bin/gcs_media_probe "$E/720.jsonl"
python3 benchmarks/scripts/network.py build/media/bin/gcs_media_probe "$E/1080.jsonl" --height 1080
python3 benchmarks/results/m17-linux/minute.py
```

Only try the larger workload after reviewing 720p. Retain failed runs. The script exits 1 when any required row fails. An unsuccessful receiver exit on an injected cut is required to prevent mistaking a recovered preview for successful recording. Original output files are never needed. The fixture generates one second of baseline H.264 with access unit delimiters and repeats it with continuous RTP sequence and 90 kHz timestamps. RTSP uses the loopback interface only, ephemeral port, one connection at a time, interleaved TCP and no audio. There is no test for TLS or hostile servers.

The probe owns the native Qt surface. Timings use steady clocks. The original 20 s trial includes a first sample before the duration timer and a 17 s recording timer from observed activity. The cut trial stops the server connection at frame 45 of generation one. The six-second preview timer spans reconnection. Per-session counters reset on reconnection while texture count covers the whole window. CPU is process CPU time divided by wall time, in percent of one core. Sample /proc at 500 ms. RSS change is the last three readings' median minus the first three. The additional minute control uses ten samples for each median and keeps process snapshots. No RSS delta proves a leak or absence of leaks. File verification separately decodes via FFprobe after receiver exit.

## Additional 720p30 preview controls

[First attempt](minute-failed.json) ended early with three interruptions. [Jitter trace enabled](minute-traced.json) and [trace disabled](minute.json) each completed one minute with one connection. Use a fresh output directory for each repetition. The original fixture offered exactly 1,800 frames. The current fixture offers 2,100 to cover startup and the full minute after first delivery. The first failure occurred well before either limit. The script requires a successful exit, one connection, at least 1,770 deliveries and expiry of the duration timer.

```bash
mkdir "$E/traced"
E="$E/traced" GST_DEBUG_NO_COLOR=1 GST_DEBUG=rtpjitterbuffer:5 \
  GST_DEBUG_FILE="$E/jitter.log" python3 benchmarks/results/m17-linux/minute.py
```

Keep native debug logs private. Trace this disposable fixture only. The results retain process samples and receiver summaries, excluding native debug output.
