#include <gcs/services/Simulation.h>

#include <algorithm>

namespace gcs
{

Simulation::Simulation(Scenario scenario, std::uint32_t seed) : scenario_(scenario), seed_(seed) {}

Result<Observation> Simulation::readAt(Milliseconds cursor, const std::stop_token& stop)
{
    using namespace std::chrono_literals;
    constexpr auto period = 50ms;
    constexpr auto duration = 2399 * period;
    if (stop.stop_requested()) {
        return Failure{Error::Cancelled};
    }
    if (cursor < 0ms || cursor > duration) {
        return Failure{Error::OutOfRange};
    }
    if (scenario_ == Scenario::Interrupted && cursor >= 5s) {
        return Failure{Error::Interrupted};
    }

    // The timeline is indexed, not a random stream. Seeking cannot change future values.
    const bool faultWindow = cursor >= 2s && cursor < 3s;
    auto available = cursor;
    if (faultWindow && scenario_ == Scenario::Missing) {
        available = 1950ms;
    } else if (faultWindow && scenario_ == Scenario::Delayed) {
        available = std::max(1950ms, cursor - 250ms);
    }

    const auto index = static_cast<std::uint32_t>(available / period);
    const auto phase = (index + seed_ % 2400U) % 2400U;
    const auto jitter = (seed_ ^ (index * 2654435761U)) % 101U;
    RawFields fields{
        12.0 + phase / 100000.0, 77.0 + index / 100000.0,           100.0 + phase / 50.0,
        5.0 + jitter / 100.0,    static_cast<double>(phase % 360U), 100.0 - index / 40.0};
    if (scenario_ == Scenario::Missing && cursor >= 3s && cursor < 4s) {
        fields.latitudeDeg.reset();
        fields.longitudeDeg.reset();
    }
    if (faultWindow && scenario_ == Scenario::Invalid) {
        fields.latitudeDeg = 91.0;
        fields.speedMps = -1.0;
        fields.batteryPct = 101.0;
    }

    Observation result{{SourceKind::Simulation, duration, 1, seed_, scenario_},
                       validate(index, index * period, fields),
                       std::nullopt};
    if (faultWindow && scenario_ == Scenario::SubsystemFailure) {
        result.simulatedFailure = Subsystem::Diagnostics;
    }
    return result;
}

Timeline Simulation::timeline() const
{
    // The simulated interruption has no samples beyond 4.95 seconds.
    return {scenario_ == Scenario::Interrupted ? 100U : 2400U,
            [scenario = scenario_, seed = seed_](std::size_t index) {
                Simulation generator(scenario, seed);
                return std::get<Observation>(generator.readAt(Milliseconds(index * 50))).sample;
            }};
}

} // namespace gcs
