#pragma once

#include <chrono>
#include <cstdint>
#include <optional>

namespace gcs
{

using Milliseconds = std::chrono::milliseconds;
using MonotonicTime = std::chrono::steady_clock::time_point;
using UtcTime = std::chrono::sys_time<Milliseconds>;
inline constexpr Milliseconds staleAfter{500};
inline constexpr Milliseconds maximumDuration{3'600'000};

enum class Validity : std::uint8_t { Missing, Invalid, Valid };

// Missing and invalid readings never carry a numeric sentinel or an old value.
template <class T> class Reading
{
public:
    Reading() = default;
    static Reading invalid()
    {
        return Reading{Validity::Invalid, std::nullopt};
    }
    static Reading valid(T value)
    {
        return Reading{Validity::Valid, value};
    }

    [[nodiscard]] Validity validity() const
    {
        return state_;
    }
    [[nodiscard]] const std::optional<T>& value() const
    {
        return value_;
    }
    bool operator==(const Reading&) const = default;

private:
    Reading(Validity state, std::optional<T> value) : state_(state), value_(value) {}
    Validity state_ = Validity::Missing;
    std::optional<T> value_;
};

struct Position {
    double latitudeDeg;
    double longitudeDeg;
    bool operator==(const Position&) const = default;
};

struct FlightState {
    std::uint64_t sequence{};
    Milliseconds time{}; // Elapsed since the start of this session.
    Reading<Position> position;
    Reading<double> altitudeMslM;
    Reading<double> speedMps;
    Reading<double> headingDeg;
    Reading<double> batteryPct;
    bool operator==(const FlightState&) const = default;
};

struct RawFields {
    std::optional<double> latitudeDeg;
    std::optional<double> longitudeDeg;
    std::optional<double> altitudeMslM;
    std::optional<double> speedMps;
    std::optional<double> headingDeg;
    std::optional<double> batteryPct;
};

[[nodiscard]] FlightState validate(std::uint64_t sequence, Milliseconds time,
                                   const RawFields& fields);
[[nodiscard]] bool hasInvalidField(const FlightState& sample);

enum class Phase : std::uint8_t {
    Idle,
    Loading,
    Paused,
    Playing,
    Seeking,
    Ended,
    Failed,
    Stopping
};
enum class Health : std::uint8_t { Unknown, Healthy, Degraded, Failed };
enum class Subsystem : std::uint8_t { Source, Diagnostics, Storage, Media };
enum class Severity : std::uint8_t { Info, Warning, Error };

struct SystemHealth {
    Subsystem subsystem = Subsystem::Source;
    Health status = Health::Unknown;
    MonotonicTime capturedAt{};
    std::uint64_t sequence{};
    Reading<double> cpuPct;
    Reading<std::uint64_t> residentBytes;
};

struct LocalInputState {
    struct Pointer {
        double xFraction;
        double yFraction;
        bool operator==(const Pointer&) const = default;
    };
    MonotonicTime capturedAt{};
    std::uint64_t sequence{};
    Reading<Pointer> pointer;
    std::uint32_t heldButtons{};

    void updatePointer(Pointer point, MonotonicTime now);
    void clear(MonotonicTime now);
};

struct ApplicationStatus {
    Phase phase = Phase::Idle;
    std::uint64_t sessionId{};
    std::uint64_t generation{};
    std::uint64_t revision{};
    Milliseconds cursor{};
};

struct HistoricalEvent {
    std::uint64_t sequence{};
    UtcTime recordedAt{};
    std::optional<std::uint64_t> sessionId;
    std::optional<Milliseconds> sessionTime;
    Severity severity = Severity::Info;
    Subsystem subsystem = Subsystem::Source;
    std::uint32_t code{};
};

} // namespace gcs
