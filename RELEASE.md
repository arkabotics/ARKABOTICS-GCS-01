# Arkabotics GCS-01 · 0.15.0-research.1

**Later packaging revision.** See [Debian revision 1](docs/release/RELEASE_NOTES.md) and the [user guide](USER_GUIDE.md). The original M15 x86-64 archive and verification record below describe the earlier handoff.

**Research prototype for trusted local video on x86-64 Linux.** Use disposable inputs and a dedicated trial folder. The recorder can publish a short clip after truncated input or stop early under load. Keep original footage separately. This build is unsuitable for operational or safety decisions.

[Launch guide](docs/release/README.md) · [Verification and measurements](docs/release/VERIFICATION.md) · [Engineering portfolio](docs/release/PORTFOLIO.md) · [Licensing](docs/release/THIRD_PARTY.md)

![Live View presenting the procedural Alpine fixture](docs/release/screenshots/live.png)

## Distribution

This is a working-tree snapshot based on Git revision `87bbfbf84a3fb5418e63b3f029d7737b50237522`. It includes the pending embedded deployment, hardware discovery and release work. The archived source and download hashes identify this build. No Git tag, remote publication or signature was created.

| Archive suffix | Contents |
| --- | --- |
| linux-x86_64 | Stripped multimedia executable, desktop entry, quick start and license notices. Requires a matching host Qt and GStreamer installation. |
| demo | Two silent synthetic video inputs, a short recording produced by this engine, its recorder report and a separate offline telemetry CSV. |
| source | C++20 and QML source, build and test definitions, CI, benchmarks, screenshots, release evidence and engineering documentation. |

In the extracted handoff directory, check all three archives with `sha256sum -c SHA256SUMS`. Extract into a new folder. Hashes detect accidental corruption. They cannot authenticate an untrusted download. Review the [runtime requirements](docs/release/README.md#runtime-contract) before launch. With the matching kit active, run the following from the folder containing the three extracted directories.

```sh
base=arkabotics-gcs-0.15.0-research.1
app="$PWD/$base-linux-x86_64/bin/gcs"
demo="$PWD/$base-demo"
"$app" --version
store="$(mktemp -d "$HOME/gcs-trial.XXXXXXXX")"
"$app" --fullscreen --video-file "$demo/Alpine.webm" --video-dir "$store"
```

For a sustained manual trial omit `--video-file` and its argument to use the local pattern. Confirm the VP8 conversion, switch to another workspace while capturing, stop and wait for verification. Open the library and play the result. Keep storage mounted through shutdown. Use the [independent file check](docs/release/VERIFICATION.md) to inspect the supplied examples.

## Engineering guide

| Question | Reference |
| --- | --- |
| Which behaviors are requirements and which are demonstrated? | [Product requirements](PRODUCT_REQUIREMENTS.md), [workspace scope](docs/WORKSPACES.md), [release evidence](docs/release/VERIFICATION.md) |
| How are modules composed? | [System architecture](ARCHITECTURE.md), [decisions](docs/adr/), [telemetry flow](docs/SESSION_DATA_FLOW.md) |
| Who owns pixels and worker lifetimes? | [Media architecture and threads](docs/MEDIA_ARCHITECTURE.md), [implemented engine](docs/MEDIA_FOUNDATION.md), [media-source contract](docs/MEDIA_INTERFACE_CONTRACT.md) |
| What is persisted and when is a file saved? | [Recording, storage and publication](docs/RECORDING_ARCHITECTURE.md), [catalog and file actions](docs/MEDIA_LIBRARY.md) |
| How do I build, stage or diagnose it? | [Build guide](BUILD_GUIDE.md), [embedded Linux](docs/EMBEDDED_LINUX.md), [debugging](DEBUGGING_GUIDE.md), [runtime dependencies](docs/release/elf-dependencies.txt) |
| How do I repeat the experiments? | [Automated tests](TEST_STRATEGY.md), [diagnostics](docs/DIAGNOSTICS.md), [workloads](benchmarks/README.md), [earlier host data](benchmarks/results/m14-linux/README.md), [budget targets](PERFORMANCE_BUDGET.md) |
| Which hardware is qualified? | [Compatibility study](docs/MEDIA_COMPATIBILITY.md), [UNO Q discovery status](docs/hardware/UNO-Q-DISCOVERY.md), [resource profiles](PERFORMANCE_CONFIGURATION.md) |

The C++ composition root owns the session across navigation. A playback worker runs the source graph. The native Qt Quick surface consumes the latest available image. The recorder takes a bounded private copy before preview replacement and transcodes on a separate output path. The GUI receives state changes and coalesced readings. Storage checks, file inspection and catalog work run off the GUI thread. Closing the application waits asynchronously for settlement. A validated publication and a catalog entry are distinct outcomes.

## Limits and next work

1. **Recording correctness first.** The [reliability audit](docs/M13_RELIABILITY_AUDIT.md) documents truncation, overload, crash recovery and slow whole-file validation. A successful decode confirms what is present. It cannot prove all intended input arrived. Reconcile interrupted writes and ambiguous publication, then repeat fault and long-duration tests.
2. **Reliability and resources.** Exceptional teardown, memory growth after repeated teardown, library notification gaps and export durability require further investigation. Trial logs and measurements do not establish unattended stability. Keep the recording limits in the launch guide.
3. **Platform trials.** Only the Linux software-rendered offscreen path was exercised for this release. Test an actual board and panel, compatible local V4L2 source, target storage and power conditions. Verify decoder choice, GPU activity, touch and sustained thermals independently. Windows has a base build path. No Windows multimedia or ARM binary is included.
4. **Integration boundary.** Current inputs are the local pattern, supported local files and a conditional raw camera adapter. The implemented recording is silent lossy WebM/VP8. Encoded remux, HEVC, external delivery, wireless transport, aircraft integration and synchronized telemetry/video are outside this release. Any future provider must negotiate format, lifetime, timing, resource bounds, cancellation and error semantics behind the media contract. No camera-to-screen, touch-to-glass or external transport latency was measured.

See the [development plan](DEVELOPMENT_PLAN.md) for the remaining qualification gates. Independent file inspection is part of this handoff. There has been no independent laboratory or commercial certification.
