#pragma once

#include <gcs/domain/Models.h>

#include <array>
#include <cstddef>
#include <functional>
#include <stop_token>
#include <string_view>
#include <variant>

namespace gcs
{

inline constexpr std::size_t maximumRecordingBytes = 16U * 1024U * 1024U;

enum class SourceKind : std::uint8_t { Simulation, Recording, Live };
enum class Scenario : std::uint8_t {
    Normal,
    Delayed,
    Missing,
    Invalid,
    Interrupted,
    SubsystemFailure
};

struct ScenarioName {
    Scenario id;
    std::string_view name;
};
inline constexpr std::array<ScenarioName, 6> scenarios{
    {{Scenario::Normal, "normal"},
     {Scenario::Delayed, "delayed"},
     {Scenario::Missing, "missing"},
     {Scenario::Invalid, "invalid"},
     {Scenario::Interrupted, "interrupted"},
     {Scenario::SubsystemFailure, "subsystem-failure"}}};
enum class Error : std::uint8_t {
    None,
    IllegalState,
    OutOfRange,
    Cancelled,
    Interrupted,
    Timeout,
    SourceFailure,
    InvalidHeader,
    InvalidRow,
    InvalidNumber,
    InvalidValue,
    InvalidTime,
    EmptyRecording,
    Capacity,
    FileAccess,
    InvalidResponse
};

struct Failure {
    Error code;
    std::size_t line{}; // One-based CSV line. Zero for errors outside a specific row.
    bool operator==(const Failure&) const = default;
};

template <class T> using Result = std::variant<T, Failure>;

struct SourceInfo {
    SourceKind kind;
    Milliseconds duration;
    std::uint32_t version;
    std::optional<std::uint32_t> seed;
    std::optional<Scenario> scenario{};
    bool operator==(const SourceInfo&) const = default;
};

struct Observation {
    SourceInfo source;
    FlightState sample;
    std::optional<Subsystem> simulatedFailure;
    bool operator==(const Observation&) const = default;
};

// Optional immutable random access for local review. No I/O, mutable source state or
// asynchronous callbacks. Indices correspond to validated sample sequences.
struct Timeline {
    std::size_t size{};
    std::function<FlightState(std::size_t)> at;
};

// One session per instance. The caller serializes all operations on a worker.
// Initial read may prepare the index. Never return a partial or future row.
class Source
{
public:
    virtual ~Source() = default;
    [[nodiscard]] virtual Timeline timeline() const
    {
        return {};
    }
    [[nodiscard]] virtual Result<Observation> readAt(Milliseconds cursor,
                                                     const std::stop_token& stop) = 0;
};

struct Snapshot {
    ApplicationStatus status;
    std::optional<SourceInfo> source;
    std::optional<FlightState> sample;
    std::optional<Failure> fault;
    SystemHealth sourceHealth;
    std::optional<Subsystem> simulatedFailure;
    std::uint64_t discardedResponses{};

    [[nodiscard]] std::optional<Milliseconds> age() const
    {
        if (!sample) {
            return std::nullopt;
        }
        return status.cursor - sample->time;
    }
    [[nodiscard]] bool stale() const
    {
        return age() > staleAfter;
    }
};

} // namespace gcs
