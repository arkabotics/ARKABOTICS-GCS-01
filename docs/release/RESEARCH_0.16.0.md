# Arkabotics GCS-01 v0.16.0-research.1

Private local research candidate. [Validation and limitations](../MILESTONE_16_VALIDATION_REPORT.md) · [User guide](../../USER_GUIDE.md) · [Recovery](../FAILURE_RECOVERY_GUIDE.md)

## Changes since 0.15.1

- Reject demonstrably shortened or unsupported open-ended file containers. Check single-track video timing at natural EOS where available. An explicit early Stop can still save the selected interval.
- Select one VP8 worker up to 720p30 and bound larger workloads by available CPUs without reducing bitrate or dropping admitted frames. Attribute overload, verification and publication time separately.
- Verify full VP8 timelines in bounded independent keyframe groups. A late valid file still produces an overdue result. Long recordings remain outside the P10 timing gate.
- Surface uncertain files after restart. Never upgrade them to owned recordings based on discovery. File publication now generates an event independently of SQLite success. Linux exports check destination directory sync.
- Add portable flight identity, connection and telemetry contracts, deterministic tests and media policy. There is no live aircraft feed or control integration.

## Compatibility

Current profiles, Qt 6.8, GStreamer, SQLite and existing package workflows are retained. Recording requires GStreamer core tee and queue elements. The current local file subset requires bounded explicit container sizes. Keep original footage. The database adds the recovery table on open. A failed migration or index write leaves media intact. Back up user data before testing and keep earlier versions separate.

For installation see the user guide. Debian ARM64 uses native system runtimes. The Ubuntu amd64 archive and deb include private Qt and depend on platform libraries and GStreamer. The Linux x86-64 CPack archive requires an existing compatible runtime kit. Check the matching SHA-256 file before use. No signature or public release is provided. Review [runtime licensing](THIRD_PARTY.md) and [bundle notices](../../packaging/DESKTOP-NOTICES.md) before redistribution.

The [0.15.0 release](RELEASE_NOTES.md), [0.15.1 compatibility evidence](LINUX_COMPATIBILITY_0.15.1.md) and [16.1 baseline](../M16_BASELINE_AUDIT.md) retain their original scope. No commercial, flight, sustained embedded or end-to-end latency qualification is implied.
