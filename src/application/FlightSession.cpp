#include <gcs/application/FlightSession.h>

namespace gcs::flight
{
Issue FlightSession::begin(Descriptor source, MonotonicTime now, std::optional<UtcTime> utc)
{
    const auto key = source.binding;
    if (key.aircraft == AircraftId{} || key.source == SourceId{} ||
        key.session <= state_.binding.session || now < state_.changed)
        return Issue::InvalidBinding;
    if (state_.connection == Connection::Connecting || state_.connection == Connection::Available)
        return Issue::IllegalState;
    source_ = source;
    state_ = {};
    state_.binding = key;
    state_.opened = state_.changed = now;
    state_.startedUtc = utc;
    state_.connection = Connection::Connecting;
    return Issue::None;
}

Issue FlightSession::connect(Binding binding, MonotonicTime now)
{
    if (binding != state_.binding)
        return Issue::WrongSession;
    if (state_.connection != Connection::Connecting)
        return Issue::IllegalState;
    if (now < state_.changed)
        return Issue::InvalidTime;
    state_.changed = now;
    state_.connection = Connection::Available;
    state_.availability = Availability::Missing;
    return Issue::None;
}

Issue FlightSession::fail(Fault fault)
{
    if (fault.binding != state_.binding)
        return Issue::WrongSession;
    if ((state_.connection != Connection::Connecting &&
         state_.connection != Connection::Available) ||
        fault.issue == Issue::None)
        return Issue::IllegalState;
    if (const auto result = close(fault.binding, fault.detected); result != Issue::None)
        return result;
    state_.failure = fault.issue;
    state_.connection =
        fault.issue == Issue::Interrupted ? Connection::Interrupted : Connection::Failed;
    return Issue::None;
}

Issue FlightSession::close(Binding binding, MonotonicTime now)
{
    if (binding != state_.binding)
        return Issue::WrongSession;
    if (state_.connection == Connection::Disconnected)
        return Issue::IllegalState;
    if (now < state_.changed || (state_.current && now < received_))
        return Issue::InvalidTime;
    state_.availability = Availability::Unavailable;
    state_.current.reset();
    state_.failure = Issue::None;
    state_.changed = now;
    state_.connection = Connection::Disconnected;
    return Issue::None;
}

Issue FlightSession::accept(const Sample& data, MonotonicTime now)
{
    if (data.binding != state_.binding)
        return Issue::WrongSession;
    if (state_.connection != Connection::Available)
        return Issue::IllegalState;
    if (data.elapsed < Milliseconds::zero() || data.captured < state_.opened ||
        data.received < data.captured || data.received < state_.changed || data.received > now)
        return Issue::InvalidTime;
    if (const auto& prior = state_.current) {
        if (data.sequence == prior->sequence)
            return Issue::Duplicate;
        if (data.sequence < prior->sequence || data.elapsed < prior->time ||
            data.captured < captured_ || data.received < received_)
            return Issue::OutOfOrder;
    }
    auto fields = data.fields;
    if (!source_.position) {
        fields.latitudeDeg.reset();
        fields.longitudeDeg.reset();
    }
    if (!source_.motion) {
        fields.altitudeMslM.reset();
        fields.speedMps.reset();
        fields.headingDeg.reset();
    }
    if (!source_.battery)
        fields.batteryPct.reset();
    captured_ = data.captured;
    received_ = data.received;
    state_.current = validate(data.sequence, data.elapsed, fields);
    return hasInvalidField(*state_.current) ? Issue::InvalidMeasurement : Issue::None;
}

State FlightSession::snapshot(MonotonicTime now) const
{
    State view = state_;
    if (view.current) {
        if (now < received_ || now - captured_ > staleAfter) {
            view.availability = Availability::Stale;
            view.current.reset();
        } else {
            view.availability = Availability::Fresh;
        }
    }
    return view;
}
} // namespace gcs::flight
