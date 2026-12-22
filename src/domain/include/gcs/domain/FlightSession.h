#pragma once
#include <gcs/domain/Models.h>

namespace gcs::flight
{
// Opaque owner-issued tokens. Zero is unbound. A reconnect opens a new session.
enum class AircraftId : std::uint64_t {};
enum class SessionId : std::uint64_t {};
enum class SourceId : std::uint64_t {};
struct Binding {
    AircraftId aircraft{};
    SessionId session{};
    SourceId source{};
    bool operator==(const Binding&) const = default;
};

enum class Connection : std::uint8_t { Disconnected, Connecting, Available, Interrupted, Failed };
enum class Availability : std::uint8_t { Unavailable, Missing, Fresh, Stale };
enum class Issue : std::uint8_t {
    None,
    InvalidBinding,
    WrongSession,
    IllegalState,
    InvalidTime,
    Duplicate,
    OutOfOrder,
    Interrupted,
    Unavailable,
    InvalidMeasurement,
    Cancelled
};

struct Sample {
    Binding binding;
    std::uint64_t sequence{};
    Milliseconds elapsed{};
    MonotonicTime captured{}; // In the receiving process's steady clock domain.
    MonotonicTime received{};
    RawFields fields;
};
struct State {
    Binding binding;
    Connection connection{};
    MonotonicTime opened{};
    MonotonicTime changed{};
    std::optional<UtcTime> startedUtc;
    Issue failure{};
    Availability availability{};
    std::optional<FlightState> current;
};
} // namespace gcs::flight
