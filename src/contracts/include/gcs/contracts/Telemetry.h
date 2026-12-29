#pragma once
#include <gcs/contracts/Source.h>
#include <gcs/domain/FlightSession.h>

namespace gcs::flight
{
enum class Fix : std::uint8_t { None, TwoD, ThreeD, Differential, RtkFloat, RtkFixed };
enum class PositionState : std::uint8_t { NoData, Valid, Degraded, Stale, Lost };

struct ObservationFrame {
    AircraftId aircraft{};
    std::uint64_t boot{}, sequence{};
    UtcTime sourceTime{};
    RawFields fields;
    Fix fix{};
    std::optional<double> relativeHomeM, courseDeg, horizontalUncertaintyM;
};

struct VehiclePosition {
    Binding binding;
    SourceKind source = SourceKind::Live;
    Connection communication = Connection::Connecting;
    PositionState validity = PositionState::NoData;
    Fix fix{};
    UtcTime sourceTime{};
    MonotonicTime captured{}, received{};
    std::optional<FlightState> current; // Decimal degrees, MSL metres, m/s, true heading.
    std::optional<double> relativeHomeM, courseDeg, horizontalUncertaintyM;
    std::optional<Position> lastKnown;
};

// The existing random-access Source remains the local replay interface.
// Streaming producers deliver one time-qualified observation per worker read.
struct Descriptor {
    Binding binding;
    SourceKind kind;
    bool position{};
    bool motion{};
    bool battery{};
};
struct Fault {
    Binding binding;
    Issue issue;
    MonotonicTime detected;
};
class TelemetrySource
{
public:
    virtual ~TelemetrySource() = default;
    [[nodiscard]] virtual Descriptor describe() const = 0;
    [[nodiscard]] virtual std::variant<Sample, Fault> next(std::stop_token stop) = 0;
};
} // namespace gcs::flight
