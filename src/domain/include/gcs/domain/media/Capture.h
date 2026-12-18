#pragma once
#include <gcs/domain/media/Video.h>

namespace gcs::video
{
enum class CapturePhase : std::uint8_t {
    Idle,
    Checking,
    Armed,
    Active,
    Draining,
    Verifying,
    Saved,
    Cancelled,
    Failed,
    Incomplete
};
enum class CaptureError : std::uint8_t {
    None,
    NoSource,
    Unsupported,
    Unavailable,
    Access,
    Space,
    Busy,
    SourceLost,
    Timing,
    Overload,
    Write,
    Finalization,
    Validation,
    Publication,
    Cancelled
};
enum class Profile : std::uint8_t { WebmVp8, Unsupported };
struct Destination {
    std::string directory;
    Profile profile = Profile::Unsupported;
    bool createDirectory{}; // Only for the application-owned default after explicit start.
};

struct Artifact {
    std::string id;
    std::string createdUtc;
    std::string identity{};
    std::uint64_t sessionId{};
    std::uint64_t bytes{};
    std::uint64_t frames{};
    std::chrono::nanoseconds duration{};
    bool limitReached{};
    Format source;
    Profile profile = Profile::WebmVp8;
};
struct CaptureState {
    CapturePhase phase{};
    CaptureError error{};
    Artifact artifact;
    std::uint64_t peakQueueBytes{};
    bool spaceWarning{};
    bool overdue{};
    bool cleanupFailed{};
};
[[nodiscard]] const char* name(CapturePhase phase);
[[nodiscard]] const char* name(CaptureError error);
} // namespace gcs::video
