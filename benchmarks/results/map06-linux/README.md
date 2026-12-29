# MAP-06 · Linux fixture results

One matched run per case on Debian 13.7 x86-64, AMD EPYC 9V74, with a two-core cgroup quota, Qt 6.8.2, Xvfb and Mesa llvmpipe. The benchmark environment sets `LP_NUM_THREADS=2` for both builds. Baseline source is `512a4bc` plus the measurement harness. The optimized build is the MAP-06 working tree. The telemetry feed and tiles are on loopback. Values are engineering observations from short runs.

## Balanced before → after

CPU uses 100% units per core. RAM is peak sampled RSS. Swap p95 is interval between observed swap notifications. GUI p99 is interval between 16 ms GUI timer ticks.
| Workload | CPU % | Peak RAM MiB | GUI p99 ms | Swap p95 ms | Map load ms | Storage writes MiB |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| baseline | 136.2 → 123.5 | 242.2 → 239.3 | 71.7 → 46.9 | 65.4 → 55.5 | — → — | 4.86 → 6.02 |
| map | 32.6 → 24.8 | 167.4 → 168.1 | 101.6 → 34.1 | 77.8 → 84.2 | 1019 → 734 | 1.19 → 0.96 |
| telemetry | 71.8 → 61.2 | 171.7 → 170.4 | 104.2 → 69.3 | 108.5 → 104.4 | 978 → 786 | 1.16 → 0.98 |
| video | 71.6 → 63.0 | 181.8 → 179.0 | 136.9 → 123.2 | 145.3 → 129.3 | 628 → 1222 | 2.13 → 1.94 |
| record | 107.0 → 74.5 | 245.8 → 246.6 | 192.3 → 154.0 | 111.4 → 165.7 | 1889 → 1611 | 2.38 → 2.73 |
| offline | 26.8 → 22.7 | 154.5 → 153.7 | 26.8 → 42.2 | 45.2 → 82.1 | 277 → 399 | 0.17 → 0.22 |
| navigation | 116.9 → 77.5 | 171.7 → 170.8 | 126.1 → 69.1 | 48.3 → 67.1 | 936 → 918 | 1.30 → 1.36 |

| Workload | UDP to canonical p95 ms | Visual polling estimate p95 ms | Optimized marker to next swap from UDP send p95 ms | Video delivered / replaced | First video frame ms | Longest video gap ms | Recording |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| baseline | 56.8 → 51.7 | — → — | — | 165 / 13 → 176 / 9 | 609 → 1175 | 240 → 179 | failed phase 9 → saved |
| telemetry | 57.6 → 58.5 | 57.0 → 109.0 | 133.2 | — | — → — | — | — |
| video | 54.1 → 56.7 | 53.0 → 103.0 | 127.4 | 163 / 17 → 166 / 13 | 999 → 952 | 137 → 292 | — |
| record | 52.4 → 51.9 | 54.0 → 114.0 | 138.0 | 157 / 26 → 168 / 12 | 730 → 893 | 501 → 790 | failed phase 9 → incomplete |
| navigation | 56.3 → 53.7 | 52.0 → 106.0 | 121.2 | — | — → — | — | — |

The polling estimate is quantized by a 50 ms observation loop. The optimized sender-to-swap metric is a different measurement and has no before value. CPU, RSS and disk I/O include startup and shutdown. Raw read counts, swap median, request counts and capture errors are in the JSON Lines files.

Active navigation CPU fell from 116.9% to 77.5% and the GUI timer p99 fell from 126.1 to 69.1 ms. Swap intervals increased in that workload as designed by the lower rendering budget. Cold load was slower in the mixed video run and warm cache load was slower in the offline run. The recording workload used less CPU and replaced fewer preview frames, but the longest arrival gap grew and recording ended incomplete with writer overload. The run without a map also produced an incomplete recording before the change. The single runs do not attribute that failure to the map. The optimized run without a map saved its recording.

## Profile workloads
| Profile | Workload | CPU % | Peak RAM MiB | Scheduled map updates | Trail projections | Cache target MiB | Recording |
| --- | --- | ---: | ---: | ---: | ---: | ---: | --- |
| efficiency | navigation | 64.7 | 167.3 | 83 | 92 | 16 | — |
| balanced | navigation | 77.5 | 170.8 | 119 | 138 | 32 | — |
| high-performance | navigation | 109.0 | 171.6 | 215 | 242 | 32 | — |
| efficiency | offline | 17.3 | 149.4 | 4 | 1 | 16 | — |
| balanced | offline | 22.7 | 153.7 | 8 | 1 | 32 | — |
| high-performance | offline | 25.1 | 154.2 | 17 | 1 | 32 | — |
| efficiency | record | 63.0 | 235.6 | 5 | 14 | 16 | incomplete |
| balanced | record | 74.5 | 246.6 | 6 | 24 | 32 | incomplete |
| high-performance | record | 71.2 | 237.1 | 5 | 42 | 32 | incomplete |

All cache-only rows produced zero style, tile or HEAD requests. The profiles used distinct rendering and projection workloads. Every optimized map-plus-recording sample ended incomplete with writer overload, including Economy.

## Provisional gates for this x86-64 fixture

| Check | Limit for this host and fixture | Observed |
| --- | --- | --- |
| Balanced navigation CPU | At most 90% of one core | 77.5% |
| Balanced navigation GUI interval p99 | At most 90 ms | 69.1 ms |
| Balanced native map with telemetry or navigation peak RSS | At most 200 MiB | At most 171 MiB |
| UDP to canonical p95 during active map cases | At most 75 ms | At most 58.5 ms in Balanced |
| Warm cache-only restart | Completed frame in 750 ms with zero requests | 399 ms, zero requests in Balanced |
| Mixed 720p recording | Saved and verified on every qualifying run | Incomplete in all three profiles |

These limits are rounded from the observed host results with margin. They are provisional regression checks, and require repeat runs before automated enforcement. Peak RSS is a short-run bound for this fixture. Physical ARM64 acceptance requires its own measurements. No GPU device or readable thermal sensor was exposed in this run. No physical camera or radio link was measured.

## Regression checks

The native build, Qt-free core build and QML lint passed. The first regression run passed 46 of 47 cases and exposed a recenter delay. After direct recenter and north-up actions were changed to project immediately, all four map tests passed on rerun. The map workspace regression also verified a 456-frame recording during its separate repeated-workspace scenario. That scenario and the six-second benchmark use different work schedules and showed different recording outcomes.
