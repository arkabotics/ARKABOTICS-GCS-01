# ARKABOTICS-GCS-01

Native C++20 and Qt Quick touchscreen research application. Milestone 04 adds a six-workspace touch shell with day and night themes. View shows simulated or locally recorded readings over a labeled static illustration. Map, Health, Inputs, Logs and Setup are explicitly incomplete. The application runs offline with no aircraft connection or control functions.

Start with the [build guide](BUILD_GUIDE.md) for Qt 6.8 prerequisites and environment setup. From the checkout root with a compatible Qt kit active, run the following.

```sh
cmake --preset debug
cmake --build --preset debug --parallel 3
ctest --preset debug
```

Launch `build/debug/bin/gcs` on Linux or `build/debug/bin/gcs.exe` on Windows. Select **Start simulation** to begin. Use the ellipsis for session details and stop, or the sun and moon for temporary theme changes. To load a specific source, try `--scenario missing --seed 42` or `--recording tests/fixtures/flight.csv`. Tests run offscreen and verify the sample data and state changes.

- [Touchscreen shell and design system](docs/DESIGN_SYSTEM.md)
- [Session data flow, scenarios and CSV format](docs/SESSION_DATA_FLOW.md)
- [Architecture](ARCHITECTURE.md) and [development plan](DEVELOPMENT_PLAN.md)
- [Coding standard](CODING_STANDARD.md) and [debugging guide](DEBUGGING_GUIDE.md)
- [Test strategy](TEST_STRATEGY.md) and [performance budget](PERFORMANCE_BUDGET.md)
