#include <gcs/SessionRunner.h>

#include <QtConcurrent/QtConcurrentRun>

namespace gcs
{
using Clock = std::chrono::steady_clock;

SessionRunner::SessionRunner(SimulationFactory makeSimulation)
{
    connect(&model_, &SessionModel::stopRequested, this, &SessionRunner::stop);
    connect(&model_, &SessionModel::playbackRequested, this,
            [this, create = std::move(makeSimulation)] {
                const auto phase = snapshot().status.phase;
                Error result = Error::IllegalState;
                if (phase == Phase::Idle && create) {
                    result = open(create(), true);
                } else if (phase == Phase::Playing) {
                    result = pause();
                } else if (phase == Phase::Paused || phase == Phase::Ended) {
                    result = play();
                }
                if (result != Error::None) {
                    emit model_.actionRejected(
                        tr("Playback unavailable. Check the session state."));
                }
            });
    connect(&model_, &SessionModel::reviewRequested, this, [this](qint64 timeMs) {
        const Milliseconds target{timeMs};
        // Review is one seek. Avoid publishing a transient pause at the old cursor.
        const bool replacing = snapshot().status.phase == Phase::Seeking;
        if (session_.seek(target, Clock::now(), Session::SeekMode::ReviewPaused) != Error::None)
            emit model_.actionRejected(tr("Position unavailable in this session"));
        else if (!replacing)
            pump();
    });
    timer_.setInterval(50);
    timer_.setTimerType(Qt::PreciseTimer);
    connect(&timer_, &QTimer::timeout, this, &SessionRunner::pump);
    connect(&watcher_, &QFutureWatcher<Completion>::finished, this, &SessionRunner::finished);
}

SessionRunner::~SessionRunner()
{
    cancellation_.request_stop();
}

Error SessionRunner::open(std::unique_ptr<Source> source, bool autoplay)
{
    if (!source) {
        return Error::SourceFailure;
    }
    const auto result = session_.open(Clock::now());
    if (result == Error::None) {
        source_ = std::move(source);
        autoplay_ = autoplay;
        cancellation_ = {};
        pump();
    }
    return result;
}

Error SessionRunner::play()
{
    const auto result = session_.play(Clock::now());
    if (result == Error::None) {
        pump();
    }
    return result;
}

Error SessionRunner::pause()
{
    const auto result = session_.pause(Clock::now());
    if (result == Error::None) {
        pump();
    }
    return result;
}

Error SessionRunner::seek(Milliseconds target)
{
    // An active seek already cleared the view. Replacing its target must not
    // queue another job or notify bindings for every drag event.
    const bool replacing = snapshot().status.phase == Phase::Seeking;
    const auto result = session_.seek(target, Clock::now());
    if (result == Error::None && !replacing) {
        pump();
    }
    return result;
}

void SessionRunner::stop()
{
    cancellation_.request_stop();
    session_.stop();
    update();
}

void SessionRunner::pump()
{
    if (const auto request = session_.poll(Clock::now())) {
        // Never capture this or any Qt object. Late delivery only targets the watcher.
        const bool opening = snapshot().status.phase == Phase::Loading;
        watcher_.setFuture(
            QtConcurrent::run([opening, ticket = *request, source = std::move(source_),
                               stop = cancellation_.get_token()]() mutable {
                Result<Observation> result = Failure{Error::SourceFailure};
                Timeline timeline;
                try {
                    result = source->readAt(ticket.cursor, stop);
                    if (opening && std::holds_alternative<Observation>(result))
                        timeline = source->timeline();
                } catch (...) {
                    // Convert provider exceptions to a terminal, observable failure.
                    return Completion{ticket, std::move(source), Failure{Error::SourceFailure}};
                }
                return Completion{ticket, std::move(source), result, std::move(timeline)};
            }));
    }
    update();
}

void SessionRunner::finished()
{
    auto reply = watcher_.future().takeResult();
    source_ = std::move(reply.source);
    session_.complete(reply.request, reply.result, Clock::now());
    if (reply.timeline.at && snapshot().status.phase == Phase::Paused)
        model_.setTimeline(std::move(reply.timeline));
    if (autoplay_ && session_.snapshot().status.phase == Phase::Paused) {
        autoplay_ = false;
        const auto result = play();
        if (result != Error::None) {
            qCritical("Autoplay rejected by session");
        }
        return;
    }
    if (snapshot().status.phase == Phase::Seeking) {
        // A newer target superseded this job. Submit only the latest one.
        pump();
    } else {
        update();
    }
}

void SessionRunner::update()
{
    const auto phase = snapshot().status.phase;
    if (phase == Phase::Failed || phase == Phase::Idle) {
        model_.setTimeline({});
        source_.reset();
        autoplay_ = false;
        cancellation_.request_stop();
    }
    if (phase == Phase::Loading || phase == Phase::Seeking || phase == Phase::Playing) {
        if (!timer_.isActive()) {
            timer_.start();
        }
    } else {
        timer_.stop();
    }
    model_.publish(snapshot());
}

} // namespace gcs
