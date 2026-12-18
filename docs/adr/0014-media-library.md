# ADR 0014 | Persist verified recording metadata and reuse the local player

**Status** · Adopted for M09 on the optional Linux media path. Supersedes the session-only list in [ADR 0013](0013-live-view-binding.md).

## Context

The previous list vanished on exit. A persistent browser requires stable dates, sorting, search and proof that a requested deletion belongs to this application. Playback and inspection must preserve the recorder’s lifetime and the existing local input restrictions.

## Decision

- Add Qt SQL with its SQLite driver to the media build. Retain the SDK-free and Qt-free builds. Use one bounded versioned index outside the recording folder. Store the recorder’s revision on verified publication. Treat discovered videos as external. Revalidate both the selected revision and catalog ownership before deletion.
- Compose a [worker service](../../src/services/media_library/Library.cpp) with a [GUI projection](../../src/presentation/LibraryModel.cpp) and one serialized job adapter. Limit the page to six, queue only the latest page request and keep the image cache bounded. Build previews from one GStreamer preroll. QML requests actions and consumes a provider URL without seeing frame buffers.
- Use the existing session’s single replacement slot for seek. Release the previous graph, reopen the same checked file, preroll and send a flushing accurate time seek before PLAYING. This reuses cancellation, timeout and stale callback fences. Only submit on slider release. Disable seeks during capture. This trades a short picture interruption for a single owner and avoids overlapping decoders for playback.
- Use deterministic offset pages within the 10,000-row ceiling. An explicit refresh or a new publication can move entries between pages. Confirmations carry a revision token rather than a mutable row number.

## Consequences

The SQLite plugin is required for library use. Index failure leaves the video on disk. Legacy clips remain playable but cannot be deleted in the application. The current target requires private local directories, Linux descriptor checks and no-replace rename. [Storage policy](../MEDIA_LIBRARY.md) covers actual limits and remaining recovery work.
