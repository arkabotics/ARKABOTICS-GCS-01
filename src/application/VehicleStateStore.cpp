#include <cmath>
#include <gcs/application/VehicleStateStore.h>

namespace gcs::flight
{
namespace
{
constexpr Milliseconds linkTimeout{3000};
}
Issue VehicleStateStore::accept(const ObservationFrame& f, MonotonicTime now, UtcTime utc)
{
    std::lock_guard lock(mutex_);
    if (f.aircraft != aircraft_ || aircraft_ == AircraftId{} || !f.boot || !f.sequence)
        return Issue::InvalidBinding;
    if (f.sourceTime > utc || f.sourceTime < utc - staleAfter || now < metadata_.received)
        return Issue::InvalidTime;
    if (generation_) {
        if (f.boot == boot_ && f.sequence == sequence_)
            return Issue::Duplicate;
        if (f.boot < boot_ || (f.boot == boot_ && f.sequence < sequence_) ||
            f.sourceTime <= metadata_.sourceTime)
            return Issue::OutOfOrder;
    }
    // Only the bridge's UTC timestamp crosses clock domains. Age thereafter is steady.
    const auto captured = now - (utc - f.sourceTime);
    if (captured < metadata_.captured)
        return Issue::InvalidTime;
    if (f.boot != boot_ || now - metadata_.received >= linkTimeout) {
        if (generation_) {
            if (auto error = session_.close(metadata_.binding, now); error != Issue::None)
                return error;
        }
        session_ = {};
        metadata_ = {};
        metadata_.binding = {aircraft_, SessionId{++generation_}, SourceId{1}};
        if (auto error =
                session_.begin({metadata_.binding, SourceKind::Live, true, true, true}, captured);
            error != Issue::None)
            return error;
        if (auto error = session_.connect(metadata_.binding, now); error != Issue::None)
            return error;
    }
    auto fields = f.fields;
    const bool quality = f.fix >= Fix::TwoD && f.fix <= Fix::RtkFixed;
    if (!quality) {
        fields.latitudeDeg.reset();
        fields.longitudeDeg.reset();
    }
    const auto elapsed =
        std::chrono::duration_cast<Milliseconds>(captured - session_.snapshot(now).opened);
    const auto result =
        session_.accept({metadata_.binding, f.sequence, elapsed, captured, now, fields}, now);
    if (result != Issue::None && result != Issue::InvalidMeasurement)
        return result;
    boot_ = f.boot;
    sequence_ = f.sequence;
    metadata_.captured = captured;
    metadata_.received = now;
    metadata_.sourceTime = f.sourceTime;
    metadata_.fix = quality ? f.fix : Fix::None;
    const auto sample = session_.snapshot(now).current;
    if (sample->position.value())
        metadata_.lastKnown = sample->position.value();
    auto validNumber = [](auto value) { return !value || std::isfinite(*value); };
    metadata_.relativeHomeM = validNumber(f.relativeHomeM) ? f.relativeHomeM : std::nullopt;
    metadata_.courseDeg = f.courseDeg >= 0 && f.courseDeg < 360 ? f.courseDeg : std::nullopt;
    metadata_.horizontalUncertaintyM =
        validNumber(f.horizontalUncertaintyM) && f.horizontalUncertaintyM >= 0
            ? f.horizontalUncertaintyM
            : std::nullopt;
    const bool invalid = result == Issue::InvalidMeasurement ||
                         metadata_.courseDeg != f.courseDeg ||
                         metadata_.relativeHomeM != f.relativeHomeM ||
                         metadata_.horizontalUncertaintyM != f.horizontalUncertaintyM;
    metadata_.validity = invalid || !sample->position.value() || f.fix == Fix::TwoD
                             ? PositionState::Degraded
                             : PositionState::Valid;
    return invalid ? Issue::InvalidMeasurement : Issue::None;
}

VehiclePosition VehicleStateStore::snapshot(MonotonicTime now) const
{
    std::lock_guard lock(mutex_);
    auto view = metadata_;
    view.binding.aircraft = aircraft_;
    if (!generation_)
        return view;
    const auto state = session_.snapshot(now);
    view.communication = state.connection;
    view.current = state.current;
    if (!view.current) {
        view.validity = PositionState::Stale;
        if (now - view.received >= linkTimeout) {
            view.validity = PositionState::Lost;
            view.communication = Connection::Interrupted;
        }
        view.relativeHomeM.reset();
        view.courseDeg.reset();
        view.horizontalUncertaintyM.reset();
        view.fix = Fix::None;
    }
    return view;
}
} // namespace gcs::flight
