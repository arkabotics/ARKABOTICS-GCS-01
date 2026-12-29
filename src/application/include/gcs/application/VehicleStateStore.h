#pragma once
#include <gcs/application/FlightSession.h>
#include <mutex>

namespace gcs::flight
{
class VehicleStateStore final
{
public:
    explicit VehicleStateStore(AircraftId aircraft) : aircraft_(aircraft) {}
    [[nodiscard]] Issue accept(const ObservationFrame& frame, MonotonicTime received, UtcTime utc);
    [[nodiscard]] VehiclePosition snapshot(MonotonicTime now) const;

private:
    mutable std::mutex mutex_;
    AircraftId aircraft_;
    FlightSession session_;
    std::uint64_t generation_{}, boot_{}, sequence_{};

    VehiclePosition metadata_;
};
} // namespace gcs::flight
