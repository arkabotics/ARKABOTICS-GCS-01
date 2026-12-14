# Debugging the shell and session

Start with the [Debug build](BUILD_GUIDE.md#configure-build-and-test). Use the same compiler, Qt kit and runtime environment that configured the tree. Run from the repository root.

## Isolate the failure

```sh
ctest --preset debug -N
ctest --preset debug -V -R '^bootstrap[.]unit$'
ctest --preset debug -V -R '^shell[.]'
ctest --preset debug -V -R '^app[.]smoke$'
ctest --preset debug -V -R '^(sources|session|recording|simulation)[.]'
```

Read `build/debug/Testing/Temporary/LastTest.log` immediately after a failing run. Each run can replace it. Check that the expected test functions actually ran.

| Symptom | Investigation |
| --- | --- |
| Qt6 or a component is missing | Check `CMAKE_PREFIX_PATH`, compiler architecture and Qt development packages. Inspect `Qt6_DIR` in the cache. Use a fresh build tree after changing kits. |
| No display, platform plugin failure or missing import | For headless runs use both offscreen settings below. Check the loaded platform, QML search paths and plugin dependencies. Never mix plugin versions. |
| Root creation fails | Break in `gcs::loadMainWindow`. Check the required application name, module URI, generated `build/debug/qml/Arkabotics/Shell/qmldir` and static plugin link. Read the original QML diagnostic before the bootstrap error. |
| Smoke test times out | Check the first swap, initial source result, queued callback and last-window close. A CTest timeout without the 15-second diagnostic may indicate a blocked GUI event loop. |
| Staged executable fails only after installation | Check native library resolution, Qt platform plugins and Qt Quick runtime modules. A staged binary can still depend on the development kit. |

For a Linux import trace, restrict the extra logging to a single launch.

```sh
QT_DEBUG_PLUGINS=1 QML_IMPORT_TRACE=1 QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=software \
  ./build/debug/bin/gcs --smoke-test
```

Trace output may contain local paths. Redact before sharing. In graphical sessions use the Debug executable with an installed debugger. Break at `main`, `gcs::loadMainWindow` and the frame callback. Use RelWithDebInfo and matching symbols for optimized failures. Keep symbols from the exact executable under investigation.

## Session and playback

Start with the [data flow](docs/SESSION_DATA_FLOW.md). Break at `Session::poll` and `Session::complete` on the GUI thread. Match the session ID, generation and request ID. An obsolete reply increments the discard counter and releases the worker. Inspect `SessionModel::publish` for the revision and validity seen by bindings. Long debugger stops can trigger the monotonic deadlines. Use `session.unit` to control time explicitly.

In a graphical session, the first command should show an interruption after about five seconds. Verify that navigation still works and **Clear** returns to idle. The second uses the offscreen smoke path and must exit with code 1 for the repeated timestamp on line 4.

```sh
./build/debug/bin/gcs --scenario interrupted
QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=software ./build/debug/bin/gcs --smoke-test --recording tests/fixtures/corrupt.csv
```

When a recording fails before parsing, check the working directory, read permissions, file type, supported volume and size. On Windows, inspect Qt debug output in a debugger for the GUI executable. Do not log row contents or local paths in a bug report.

## Inspect the shell

For layout issues, use the [capture procedure](TEST_STRATEGY.md#milestone-04-shell-checks) and record logical window size, platform font, device pixel ratio and rendering backend. A missing image should be diagnosed through the `Arkabotics.Shell` resource path. Missing metric values are expected at idle, after failure and when stale. Check the model's validity and age before changing the view. Missing QML types require the matching runtime modules and both generated module registrations.

## Sanitizers

```sh
cmake --preset sanitize
cmake --build --preset sanitize --parallel 3
ctest --preset sanitize
```

This separate tree enables `GCS_ENABLE_ASAN` and `GCS_ENABLE_UBSAN`. Set either option to `OFF` in a separate configuration to isolate a report. The combined preset requires GCC or a GNU-style Clang driver with both runtimes. MSVC and clang-cl are outside this sanitizer configuration. A failed link probe or runtime startup is a failed environment check.

Capture the first complete stack trace, compiler version and failing test. Keep sanitizers enabled while reproducing. Check that the failing frame belongs to project code before attributing it. These builds instrument the handwritten targets. The installed Qt binaries are separate. Never use sanitized timing for release acceptance.
