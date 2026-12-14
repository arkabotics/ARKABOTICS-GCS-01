#include <gcs/domain/Models.h>

#include <cmath>

namespace gcs
{
namespace
{
Reading<double> number(std::optional<double> input, bool inRange)
{
    if (!input) {
        return {};
    }
    return std::isfinite(*input) && inRange ? Reading<double>::valid(*input)
                                            : Reading<double>::invalid();
}

Reading<Position> coordinates(std::optional<double> lat, std::optional<double> lon)
{
    if (!lat && !lon) {
        return {};
    }
    if (!lat || !lon || !std::isfinite(*lat) || !std::isfinite(*lon) || std::abs(*lat) > 90 ||
        std::abs(*lon) > 180) {
        return Reading<Position>::invalid();
    }
    return Reading<Position>::valid({*lat, *lon});
}
} // namespace

FlightState validate(std::uint64_t sequence, Milliseconds time, const RawFields& f)
{
    return {sequence,
            time,
            coordinates(f.latitudeDeg, f.longitudeDeg),
            number(f.altitudeMslM, true),
            number(f.speedMps, f.speedMps >= 0),
            number(f.headingDeg, f.headingDeg >= 0 && f.headingDeg < 360),
            number(f.batteryPct, f.batteryPct >= 0 && f.batteryPct <= 100)};
}

bool hasInvalidField(const FlightState& sample)
{
    return sample.position.validity() == Validity::Invalid ||
           sample.altitudeMslM.validity() == Validity::Invalid ||
           sample.speedMps.validity() == Validity::Invalid ||
           sample.headingDeg.validity() == Validity::Invalid ||
           sample.batteryPct.validity() == Validity::Invalid;
}

void LocalInputState::updatePointer(Pointer point, MonotonicTime now)
{
    const auto normalized = [](double v) { return v >= 0.0 && v <= 1.0; };
    pointer = normalized(point.xFraction) && normalized(point.yFraction)
                  ? Reading<Pointer>::valid(point)
                  : Reading<Pointer>::invalid();
    capturedAt = now;
    ++sequence;
}

void LocalInputState::clear(MonotonicTime now)
{
    pointer = {};
    heldButtons = 0;
    capturedAt = now;
    ++sequence;
}

} // namespace gcs
