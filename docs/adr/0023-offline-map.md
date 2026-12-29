# ADR 0023 · Native cache and separate regional archives

## Context

Aircraft state has a different lifetime and failure model from map resources. A radio connection can remain healthy while an Internet route, style, tile or storage volume fails. The pinned renderer reports frame completion without a completeness manifest.

## Decision

Keep the ambient cache in QMapLibre Core 3.0.0. Use its supported size, path, client and network-mode APIs. Restrict global MapLibre network-mode changes to the single map workspace. The mode has no effect on the vehicle store or video. Check the style endpoint once per online render attempt with a bounded, identifiable HEAD request. A successful response only establishes endpoint availability at that time. Report missing or uncertain coverage explicitly.

Keep cache admission, inspection and disk checks on workers. During a process lifetime, hold an exclusive cache lock. Preserve a suspect database before creating its replacement. Never apply telemetry recording ownership or cleanup rules to this database. Preserve the viewport separately.

The Qt wrapper does not expose a region manager with enforceable per-download byte and tile ceilings. Disable regional downloads. A separate read-only RegionalMap contract reserves verified coverage, provenance date, attribution and bounded tile reads for future authorized archives. No archive parser or importer ships in this change.

## Consequences

Cached resources may expire or be evicted at any time. Restrict coverage claims to evidence. Cache availability does not establish mission readiness. An empty cache, a missing SQL driver or a denied storage location still permits aircraft observation. See [operator guidance and verification boundaries](../MAP_05.md).
