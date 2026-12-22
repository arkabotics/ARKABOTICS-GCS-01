#include <gcs/application/media/Lifecycle.h>
#include <gcs/domain/media/SourcePolicy.h>

#include <algorithm>
#include <utility>

namespace gcs::video
{
using namespace std::chrono_literals;

bool Lifecycle::active() const
{
    const auto p = state_.phase;
    return p == Phase::Reconnecting || p == Phase::Opening || p == Phase::Running ||
           p == Phase::Stalled || p == Phase::Stopping;
}

void Lifecycle::disconnect()
{
    if (network_ && !active() && !state_.cleanupFailed) {
        state_.phase = Phase::Idle;
        state_.failure = {};
        state_.latest.reset();
    }
}

void Lifecycle::open(Clock::time_point now, bool network, unsigned retry)
{
    if (active() || state_.cleanupFailed)
        return;
    const auto next = state_.id + 1;
    state_ = {};
    state_.id = next;
    network_ = network;
    state_.phase = network && retry ? Phase::Reconnecting : Phase::Opening;
    started_ = now;
}

std::optional<Clock::time_point> Lifecycle::deadline() const
{
    switch (state_.phase) {
    case Phase::Reconnecting:
    case Phase::Opening:
        return started_ + 5s;
    case Phase::Running:
        return state_.latest->arrival + frameExpiry;
    case Phase::Stalled:
        return state_.latest->arrival + 5s;
    case Phase::Stopping:
        if (!state_.overdue)
            return stopping_ + 3s;
        break;
    default:
        break;
    }
    return {};
}

bool Lifecycle::receive(Observation frame)
{
    if (!active() || state_.phase == Phase::Stopping)
        return false;
    check(frame.arrival);
    if (state_.phase == Phase::Stopping)
        return false;
    if (state_.latest) {
        if (frame.format != state_.latest->format) {
            stop(frame.arrival, {Error::UnsupportedFormat, Stage::Decode});
            return false;
        }
        state_.longestGap = std::max(state_.longestGap, frame.arrival - state_.latest->arrival);
    } else {
        state_.firstFrame = frame.arrival - started_;
    }
    state_.latest = std::move(frame);
    ++state_.delivered;
    state_.phase = Phase::Running;
    return true;
}

void Lifecycle::stop(Clock::time_point now, Failure reason)
{
    if (!active() || state_.phase == Phase::Stopping)
        return;
    state_.failure = reason;
    stopping_ = now;
    state_.phase = Phase::Stopping;
}

void Lifecycle::check(Clock::time_point now)
{
    const auto due = deadline();
    if (!due || now < *due)
        return;
    if (state_.phase == Phase::Stopping) {
        state_.overdue = true;
    } else if (state_.latest && now < state_.latest->arrival + 5s) {
        state_.phase = Phase::Stalled;
    } else {
        stop(now, {Error::Timeout, Stage::Input});
    }
}

void Lifecycle::released(Failure failure, bool cleanupFailed)
{
    if (!active())
        return;
    const bool stopped = state_.phase == Phase::Stopping;
    state_.cleanupFailed = cleanupFailed;
    if (state_.failure.code == Error::None)
        state_.failure = failure;
    if (state_.latest && state_.failure.code == Error::SourceUnavailable)
        state_.failure = {Error::Interrupted, Stage::Input};
    if (cleanupFailed && state_.failure.code == Error::None)
        state_.failure = {Error::CleanupFailed, Stage::Shutdown};
    if (!stopped && !state_.latest && state_.failure.code == Error::None)
        state_.failure = {Error::DecodeFailed, Stage::Decode};

    if (network_ && !cleanupFailed) {
        if (state_.failure.code == Error::MissingPlugin ||
            state_.failure.code == Error::UnsupportedFormat) {
            state_.phase = Phase::Unsupported;
            return;
        }
        if (state_.failure.code == Error::None && !stopped)
            state_.failure = {Error::Interrupted, Stage::Input};
    }
    switch (state_.failure.code) {
    case Error::None:
        state_.phase = stopped ? Phase::Idle : Phase::Ended;
        break;
    case Error::BackendUnavailable:
    case Error::MissingPlugin:
    case Error::SourceUnavailable:
        state_.phase = Phase::Unavailable;
        break;
    case Error::Timeout:
    case Error::Interrupted:
        state_.phase = Phase::Interrupted;
        break;
    default:
        state_.phase = Phase::Failed;
    }
}

void Lifecycle::totals(std::uint64_t received, std::uint64_t replaced)
{
    state_.received = received;
    state_.replaced = replaced;
}
} // namespace gcs::video
