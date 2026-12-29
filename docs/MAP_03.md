# MAP-03 · Aircraft position input

This development interface requires an operator-provided local gateway for the actual aircraft link. No deployed protocol or aircraft has been qualified. The application never transmits commands. See [ADR 0022](adr/0022-live-position.md).

## Start a session

Run `gcs --desktop --live-position 7:14570` to select vehicle 7 and receive on IPv4 loopback port 14570. Change both numbers for your installation. Port binding failure exits the application. The switch excludes `--scenario`, `--seed` and CSV `--recording`. Exit and relaunch to change aircraft or source. Independent video recording remains available.

Use a trusted host. Any local process with access to this socket can claim a vehicle identity. Keep simulation and replay on their own inputs. Never forward a test generator or recording as LIVE. The LIVE label identifies the selected gateway input and does not verify aircraft authenticity or video synchronization.

## SBC gateway v1

Send one UTF-8 JSON object per UDP datagram, at most 1024 bytes. Use unique keys and numeric integers. No packet is acknowledged. Required fields follow.

| Key | Meaning |
| --- | --- |
| version, source | Integer 1 and string `LIVE` |
| vehicle | Configured positive vehicle ID |
| boot | Positive persistent counter increasing on each aircraft reboot |
| seq | Positive observation number, strictly increasing within one boot, including reconnects |
| utc_ms | Acquisition time in Unix milliseconds, strictly increasing across boots. Synchronize to the receiver clock. Never restamp buffered observations. |
| fix | 0 no fix, 1 two-dimensional, 2 three-dimensional, 3 differential, 4 RTK float, 5 RTK fixed |

IDs, counters and times must fit positive signed 64-bit integers. Use omitted keys or JSON null for unknown optional fields. Translate protocol sentinels upstream. Numeric zero is a measurement. Optional integers must fit signed 32-bit values.

| Key | Wire unit | Canonical value |
| --- | --- | --- |
| lat_e7, lon_e7 | WGS 84 degrees × 10⁷ | Double latitude ±90°, longitude ±180°, both required for a marker |
| msl_mm | mm above mean sea level | metres MSL |
| home_mm | mm above the established home altitude | metres relative to home |
| heading_cdeg | hundredths of a degree clockwise from true north | aircraft heading [0, 360)° |
| course_cdeg | same convention | ground track [0, 360)°, never substituted for heading |
| speed_cms | cm/s | nonnegative ground speed in m/s |
| hacc_mm | mm | nonnegative horizontal uncertainty in metres |
| battery_pct | percent | 0 through 100 |

## Display and recovery

| State | Meaning |
| --- | --- |
| NO DATA | Waiting for the first accepted frame. No default position. |
| VALID | Fresh coordinate pair with 3D or better fix and no invalid measurements. |
| DEGRADED | 2D fix, invalid measurement, missing coordinates or no fix. Only usable coordinates with a fix get a marker. |
| STALE | Acquisition age exceeds 500 ms. Hide current readings and marker. Label any retained coordinates as last known. |
| LOST | Three seconds without accepted communication. A newer valid envelope starts a new session and clears the previous trail and last position. |

Malformed, future, already stale, duplicate, foreign or regressing packets do not refresh the connection. A newer boot allows sequence restart and clears prior observations. A well-formed no-fix frame maintains communication and withdraws the current position. Last-known coordinates are historical only. The map projects latitudes within Web Mercator coverage. Use Center to move the camera. A circular marker has unknown heading. The arrow rotates with true heading minus map bearing. Map service availability never gates telemetry. The fallback training sheet has fictional terrain and limited coverage.

One GUI turn processes at most 32 packets and publishes the latest state. A 50 ms timer runs while receiving or checking expiry, then sleeps on loss. The rolling trail retains at most 2,000 displayed samples and draws at most 120 seconds. Intermediate frames can be omitted. No live observations are written to the replay store.

## Verification

Run `ctest --test-dir build/map-media -R 'flight[.]|map.workspace' --output-on-failure` with a working OpenGL display. The tests use isolated fixture data, a local UDP socket and local vector tiles. Before deployment, verify the gateway clock, boot persistence, identity binding, fix mapping, altitude datum and heading convention against aircraft logs. Measure dropout, CPU, memory, battery and thermal behavior during video recording on target hardware.
