# M16 · Local recording hardening

Use [the validation report](../../../docs/MILESTONE_16_VALIDATION_REPORT.md) for interpretation and the [16.1 report](../../../docs/M16_BASELINE_AUDIT.md) for pre-change conditions. The inputs are generated in disposable directories. Use an activated Qt 6.8.2 and GStreamer 1.26.2 kit with FFmpeg and Python. Run each measurement serially without compilers or analysis competing for CPU.

```bash
export QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=software
export T=$(mktemp -d)
export HOME="$T/home" XDG_CONFIG_HOME="$T/config" XDG_DATA_HOME="$T/data"
export XDG_CACHE_HOME="$T/cache" XDG_RUNTIME_DIR="$T/runtime" TMPDIR="$T/tmp"
export GST_REGISTRY="$T/registry.bin" PYTHONDONTWRITEBYTECODE=1
mkdir -p "$HOME" "$XDG_CONFIG_HOME" "$XDG_DATA_HOME" "$XDG_CACHE_HOME" "$TMPDIR"
mkdir -m700 "$XDG_RUNTIME_DIR"
cmake --preset media
cmake --build --preset media --parallel 4
cmake --build build/media --target gcs_bench_ui check-qml -j4
ctest --preset media --output-on-failure
python3 benchmarks/scripts/test_benchmarks.py
python3 benchmarks/scripts/finalization.py build/media "$T/ui120.json" --seconds 120
python3 benchmarks/scripts/workspaces.py build/media "$T/tours.jsonl"
python3 benchmarks/scripts/long_run.py build/media/bin/gcs_media_probe "$T/extended.json"
```

Use a fresh output path for each trial. The finalization and extended commands deliberately exit nonzero for a missed deadline, even for matching media. Keep the JSON from those runs. Do not compare the UI Stop-to-library proxy directly with the probe’s worker-only interval. Desktop swaps are proxies. No hardware source or real-time claim follows from this workload.

The evidence bundle in the local release directory contains the audit drivers, invocation log, stage timings, process samples, XML and fault results. Set A to the extracted helpers directory and E to a fresh results directory. Use the source.py, pairs.py, load.py, fs.py, faults.py, crash.py and cycles.py drivers with Python from the repository root. The Linux fault drivers expect a single-config Ninja media build and relink disposable executables using its compile database. The crash driver retains the audit hooks and adds a timed Recover request before each scan. Exit 81 or 82 is intentional. The one-CPU trials use short-lived CPU competitors. Only run them on a disposable development host.

## Interpreting the summary

The JSON is a projection of the observations. The ui120, pairs and tours trials followed the verifier and catalog work. The sourcefinal, pressure, fs, faults, crash and extended trials include further hardening before the final encoder adjustment. The extended2, pressure2 and uiFinal trials use the one-worker policy through 720p30. The flight close contract was tightened between extended2 and pressure2, independently of the media engine. Durations use monotonic clocks. Percentiles use nearest rank. The full 16.1 baseline files were left untouched.

The encoderControl trials use 6.4 s of preview and 5 s of recording, first unrestricted and then pinned to CPUs 0 and 1. encoderContended adds one then two pinned competitors. Each set alternates 2, 1, 1, 2 encoder workers. CPU here is child CPU seconds, peak is raw queue bytes, and push, queue and gap are maxima in ms. Frames count admissions, including on failure. To repeat from the final tree use the evidence bundle’s scripts/encoder_trial.py with T exported as an empty writable scratch directory. It adapts the earlier comparison scripts to build the two-worker control outside the repository. Use a disposable Linux host with these CPU IDs available. The individual earlier scripts assume a two-worker build.
