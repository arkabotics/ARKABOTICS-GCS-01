# Milestone 14.1 · Arduino UNO Q discovery

**Pending physical evidence.** The initial cloud attempt used an incorrect hostname. The corrected SSH target is `arduino@Arka-UNOQ`, reachable only from the owner’s local environment. SSH stopped before host-key verification or authentication. The workstation's existing SSH authentication was never tested from here. No board commands ran, and no software was installed. The earlier [x86-64 measurements](../../benchmarks/results/m14-linux/README.md) describe the lab host only.

## Repository reconciliation

The workstation path `~/Projects/Arkabotics-GCS-01` is absent from this cloud environment. The matching checkout at `/workspace/ARKABOTICS-GCS-01` is on `work`. The fetched GitHub default branch `arkabotics/ARKABOTICS-GCS-01:main`, origin/main and HEAD all resolved to `87bbfbf84a3fb5418e63b3f029d7737b50237522` (test error resolved). Ahead and behind counts were both zero. No merge or branch switch was needed. There were no staged changes. The 24 modified files and 20 existing untracked files include M14 deployment work absent from that commit. The tracked diff and all 20 untracked file hashes were unchanged after inspection. No push was performed.

## Physical evidence required

All board observations below remain **unknown**, including which dependencies are absent. The [reference specifications](../../EMBEDDED_OPTIMIZATION_GUIDE.md#reference-and-evidence) are planning assumptions.

| Area | Compare against the collected evidence |
| --- | --- |
| CPU and OS | Verify device-tree identity, little-endian AArch64, arm64 Debian userspace, 64-bit ABI, kernel, cores and clocks. Confirm procfs and driver support. |
| Memory | Check total and available memory and swap at capture time. Start with one native build job on the 4 GB reference. Monitor memory pressure separately under load. |
| Storage | Check per-volume capacity, free space and filesystem type. Prefer persistent ext4 for recording. Check the 16 GiB directory quota, closing reserve, no-replace publication and sync behavior separately. No write test in discovery. |
| Compiler and tools | C++20 compiler and standard library, CMake ≥ 3.25, Ninja and pkg-config. Media tests need FFmpeg with libvpx and libx264. The benchmark scripts require Python ≥ 3.11. |
| Qt | Qt ≥ 6.8 Quick, Concurrent and SQL with QSQLITE for the library. Check QML modules, QPA and fonts. Test and QuickTest are required for test builds. Missing pkg-config metadata alone cannot exclude a separate Qt kit. |
| Multimedia | GStreamer ≥ 1.22 core, app and video development modules. Check exact factories against the [native procedure](../EMBEDDED_LINUX.md). Registry entries may be stale or absent. The adapter explicitly selects software vp8dec, openh264dec and vp8enc. Hardware codec support and active usage require separate evidence. |
| GPU and display | Correlate DRM driver, render nodes, API inventory, connector modes and active local session. An SSH shell can have no display variables while the board runs a compositor. Verify the actual Qt renderer and touchscreen on the panel later. |
| Camera | Distinguish raw V4L2 capture from codec nodes. Inspect progressive raw formats convertible to BGRx within 1920 × 1080 and 5–60 fps. No video stream is started. |
| Thermal | Identify thermal-zone and hwmon labels and raw values. A snapshot cannot establish sustained cooling, power or throttling. |

## Collect from the workstation

Run the [collector](collect-uno-q.sh) with Bash on the workstation that already trusts the board. It defaults to the specified project root. It checks the GitHub origin, fetches main and only fast-forwards a clean local main with verified ancestry. It leaves dirty, diverged, detached or other branches untouched. It never pushes. It runs unprivileged queries over strict, non-interactive SSH and writes a timestamped Markdown file under the workstation project's docs/hardware directory on success. Review that file for local paths and device identifiers before sharing.

Attach the timestamped file for comparison. Distinguish tools missing from PATH, missing development metadata, permission failures and actual unsupported features. Leave [device gates](../../PERFORMANCE_BUDGET.md#embedded-gates) open until tested. No installation, runtime qualification or recording benchmark is part of this discovery.
