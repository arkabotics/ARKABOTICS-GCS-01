#include <gcs/application/Session.h>

#include <algorithm>

namespace gcs
{
using namespace std::chrono_literals;

void Session::transition(Phase phase)
{
    snapshot_.status.phase = phase;
    ++snapshot_.status.revision;
}

Error Session::open(MonotonicTime now)
{
    if (snapshot_.status.phase != Phase::Idle) {
        return Error::IllegalState;
    }
    snapshot_.status.sessionId = ++nextSession_;
    waitingSince_ = now;
    transition(Phase::Loading);
    return Error::None;
}

Error Session::play(MonotonicTime now)
{
    if (snapshot_.status.phase == Phase::Ended) {
        beginSeek(0ms, true, now);
        return Error::None;
    }
    if (snapshot_.status.phase != Phase::Paused) {
        return Error::IllegalState;
    }
    anchor_ = now;
    anchorCursor_ = snapshot_.status.cursor;
    transition(anchorCursor_ == snapshot_.source->duration ? Phase::Ended : Phase::Playing);
    return Error::None;
}

Milliseconds Session::cursorAt(MonotonicTime now) const
{
    const auto elapsed = std::chrono::duration_cast<Milliseconds>(now - anchor_);
    return std::min(snapshot_.source->duration, anchorCursor_ + std::max(elapsed, 0ms));
}

Error Session::pause(MonotonicTime now)
{
    if (snapshot_.status.phase != Phase::Playing) {
        return Error::IllegalState;
    }
    beginSeek(cursorAt(now), false, now);
    return Error::None;
}

Error Session::seek(Milliseconds target, MonotonicTime now, SeekMode mode)
{
    const auto phase = snapshot_.status.phase;
    if (phase != Phase::Paused && phase != Phase::Playing && phase != Phase::Seeking &&
        phase != Phase::Ended) {
        return Error::IllegalState;
    }
    if (target < 0ms || target > snapshot_.source->duration) {
        return Error::OutOfRange;
    }
    const bool resume = mode == SeekMode::PreservePlayback &&
                        (phase == Phase::Playing || (phase == Phase::Seeking && resume_));
    beginSeek(target, resume, now);
    return Error::None;
}

void Session::beginSeek(Milliseconds target, bool resume, MonotonicTime now)
{
    ++snapshot_.status.generation;
    snapshot_.status.cursor = target;
    snapshot_.sample.reset();
    snapshot_.simulatedFailure.reset();
    waitingSince_ = now;
    resume_ = resume;
    transition(Phase::Seeking);
}

void Session::clear()
{
    const auto revision = snapshot_.status.revision;
    const auto discarded = snapshot_.discardedResponses;
    snapshot_ = {};
    snapshot_.status.revision = revision + 1;
    snapshot_.discardedResponses = discarded;
}

void Session::stop()
{
    if (snapshot_.status.phase == Phase::Idle || snapshot_.status.phase == Phase::Stopping) {
        return;
    }
    if (!inFlight_) {
        clear();
        return;
    }
    ++snapshot_.status.generation;
    snapshot_.sample.reset();
    snapshot_.simulatedFailure.reset();
    transition(Phase::Stopping);
}

void Session::fail(Failure error, MonotonicTime now)
{
    snapshot_.fault = error;
    snapshot_.sample.reset();
    snapshot_.simulatedFailure.reset();
    snapshot_.sourceHealth.status = Health::Failed;
    snapshot_.sourceHealth.capturedAt = now;
    ++snapshot_.sourceHealth.sequence;
    ++snapshot_.status.generation;
    transition(Phase::Failed);
}

void Session::checkDeadline(MonotonicTime now)
{
    const auto phase = snapshot_.status.phase;
    if (!inFlight_ || phase == Phase::Stopping || phase == Phase::Failed) {
        return;
    }
    const auto elapsed = now - waitingSince_;
    if (elapsed >= (phase == Phase::Loading ? 10s : 5s)) {
        fail({Error::Timeout}, now);
    } else if (phase == Phase::Playing && elapsed >= 1s &&
               snapshot_.sourceHealth.status != Health::Degraded) {
        snapshot_.sourceHealth.status = Health::Degraded;
        snapshot_.sourceHealth.capturedAt = now;
        ++snapshot_.sourceHealth.sequence;
        ++snapshot_.status.revision;
    }
}

std::optional<Request> Session::poll(MonotonicTime now)
{
    checkDeadline(now);
    if (inFlight_) {
        return std::nullopt;
    }
    const auto& status = snapshot_.status;
    auto target = status.cursor;
    if (status.phase == Phase::Playing) {
        target = cursorAt(now);
        if (target <= status.cursor) {
            return std::nullopt;
        }
        waitingSince_ = now;
    } else if (status.phase != Phase::Loading && status.phase != Phase::Seeking) {
        return std::nullopt;
    }
    inFlight_ = Request{status.sessionId, status.generation, ++nextRequest_, target};
    return inFlight_;
}

void Session::complete(Request request, const Result<Observation>& result, MonotonicTime now)
{
    if (inFlight_ != request) {
        ++snapshot_.discardedResponses;
        ++snapshot_.status.revision;
        return;
    }
    checkDeadline(now);
    inFlight_.reset();
    auto& status = snapshot_.status;
    if (request.generation != status.generation || request.sessionId != status.sessionId) {
        ++snapshot_.discardedResponses;
        ++status.revision;
        if (status.phase == Phase::Stopping) {
            clear();
        }
        return;
    }
    if (const auto* error = std::get_if<Failure>(&result)) {
        fail(*error, now);
        return;
    }

    const auto& observation = std::get<Observation>(result);
    const auto& source = observation.source;
    if (source.kind == SourceKind::Live || source.duration > maximumDuration ||
        request.cursor > source.duration || observation.sample.time < 0ms ||
        observation.sample.time > request.cursor ||
        (snapshot_.source && *snapshot_.source != source)) {
        fail({Error::InvalidResponse}, now);
        return;
    }

    snapshot_.source = source;
    snapshot_.sample = observation.sample;
    snapshot_.simulatedFailure = observation.simulatedFailure;
    status.cursor = request.cursor;
    auto& health = snapshot_.sourceHealth;
    health.capturedAt = now;
    ++health.sequence;
    health.status = snapshot_.stale() || hasInvalidField(observation.sample) ? Health::Degraded
                                                                             : Health::Healthy;

    if (status.phase == Phase::Loading) {
        transition(Phase::Paused);
    } else if (status.cursor == source.duration) {
        transition(Phase::Ended);
    } else if (status.phase == Phase::Seeking) {
        anchor_ = now;
        anchorCursor_ = status.cursor;
        transition(resume_ ? Phase::Playing : Phase::Paused);
    } else {
        ++status.revision;
    }
}

} // namespace gcs
