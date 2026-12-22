#pragma once
#include <gcs/contracts/Telemetry.h>

namespace gcs::flight
{
// One serialized application owner. No timers, transport, worker or history.
class FlightSession final
{
public:
    [[nodiscard]] Issue begin(Descriptor source, MonotonicTime now,
                              std::optional<UtcTime> utc = {});
    [[nodiscard]] Issue connect(Binding binding, MonotonicTime now);
    [[nodiscard]] Issue fail(Fault fault);
    [[nodiscard]] Issue accept(const Sample& data, MonotonicTime now);
    [[nodiscard]] State snapshot(MonotonicTime now) const;
    [[nodiscard]] Issue close(Binding binding, MonotonicTime now);

private:
    Descriptor source_{};
    State state_{};
    MonotonicTime captured_{};
    MonotonicTime received_{};
};
} // namespace gcs::flight
