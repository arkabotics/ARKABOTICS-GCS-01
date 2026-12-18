#pragma once
#include <functional>
#include <gcs/domain/Models.h>
#include <vector>

namespace gcs
{
enum class EventCode : std::uint8_t {
    Launch,
    Loading,
    Playing,
    Paused,
    Seeking,
    Ended,
    Stopped,
    SourceFailure,
    VideoRunning,
    VideoUnavailable,
    RecordingStarted,
    RecordingFailed,
    RecordingSaved,
    StorageWarning,
    SourceWarning,
    SourceRecovered,
    SettingsChanged,
    LogPaused,
    LogResumed
};
inline constexpr std::size_t retainedEvents = 256;
using Events = std::vector<HistoricalEvent>;
// Empty batch reads the previous history in chronological order. Nonempty batches
// append atomically, returning an empty vector on success. Null means unavailable.
using EventStore = std::function<std::optional<Events>(const Events&)>;
} // namespace gcs
