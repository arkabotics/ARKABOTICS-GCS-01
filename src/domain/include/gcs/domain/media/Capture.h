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
enum class Pressure : std::uint8_t { None, Slots, Allocation, QueueAge, Push, Credit };
[[nodiscard]] const char* name(Pressure cause);

// Worker-side monotonic measurements. Negative means the boundary was never reached.
struct CaptureTimings {
    using Ms = std::chrono::duration<double, std::milli>;
    Ms start{-1};
    Ms maxQueueAge{-1};
    Ms maxPush{-1};
    Ms drain{-1};
    Ms seal{-1};
    Ms verify{-1};
    Ms publish{-1};
    Ms stopToPublication{-1};
    Ms stopToTerminal{-1};
};
struct CaptureState {
    CapturePhase phase{};
    CaptureError error{};
    Artifact artifact;
    std::uint64_t peakQueueBytes{};
    bool spaceWarning{};
    bool overdue{};
    bool cleanupFailed{};
    Pressure pressure{};
    CaptureTimings timings{};
};
[[nodiscard]] const char* name(CapturePhase phase);
[[nodiscard]] const char* name(CaptureError error);
} // namespace gcs::video
