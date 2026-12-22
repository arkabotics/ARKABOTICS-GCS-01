#pragma once

#include <chrono>
#include <cstdint>
#include <optional>
#include <string>
#include <variant>

namespace gcs::video
{
using Clock = std::chrono::steady_clock;

struct TestPattern {
    // Zero runs until stopped. A finite live producer exercises interruption.
    int frameLimit{};
};
struct Clip {
    std::string localPath;
    std::string identity{};
    std::chrono::milliseconds offset{};
};
struct Camera {
    unsigned index{};
};
// Session-only input. No authentication fields, persistence or diagnostic serialization.
struct Network {
    std::string endpoint;
    unsigned latencyMs{200};
    unsigned retries{2};
};
using Source = std::variant<TestPattern, Clip, Camera, Network>;

enum class Phase : std::uint8_t {
    Idle,
    Opening,
    Running,
    Stalled,
    Stopping,
    Ended,
    Unavailable,
    Interrupted,
    Failed,
    Reconnecting,
    Unsupported
};
enum class Stage : std::uint8_t { Admission, Input, Decode, Display, Shutdown };
enum class Error : std::uint8_t {
    None,
    InvalidRequest,
    SourceUnavailable,
    UnsupportedFormat,
    BackendUnavailable,
    MissingPlugin,
    DecodeFailed,
    Interrupted,
    Timeout,
    OutputUnavailable,
    CleanupFailed
};
struct Failure {
    Error code{};
    Stage stage{};
    [[nodiscard]] bool retryable() const;
    bool operator==(const Failure&) const = default;
};

struct Format {
    int width{};
    int height{};
    int rateNumerator{};
    int rateDenominator{};
    int aspectWidth{};
    int aspectHeight{};
    int strideBytes{};
    std::string layout;
    std::string decoder;
    std::string colorimetry;
    // Known only when the backend can identify the path that produced the frame.
    std::optional<bool> hardwareDecodeUsed{};
    bool operator==(const Format&) const = default;
};

struct Observation {
    Format format;
    std::optional<std::chrono::nanoseconds> pts;
    Clock::time_point arrival;
};

struct Snapshot {
    std::uint64_t id{};
    Phase phase{};
    Failure failure;
    bool cleanupFailed{};
    bool overdue{};
    std::optional<Observation> latest;
    std::uint64_t delivered{};
    std::uint64_t replaced{};
    std::uint64_t received{};
    std::optional<Clock::duration> firstFrame;
    Clock::duration longestGap{};
};

[[nodiscard]] const char* name(Phase phase);
[[nodiscard]] const char* name(Error code);
[[nodiscard]] const char* name(Stage stage);
[[nodiscard]] bool valid(const Source& source);
} // namespace gcs::video
