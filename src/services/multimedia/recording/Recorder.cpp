#include "Attempt.h"
#include <QtCore/QThread>
#include <atomic>
#include <gcs/domain/media/SourcePolicy.h>

namespace gcs::video
{
class Feed
{
public:
    std::atomic<std::shared_ptr<Attempt>> current;
};

Recorder::Recorder(RecordingPorts ports) : ports_(std::move(ports)), feed_(std::make_shared<Feed>())
{
    progress_.setInterval(100);
    connect(&progress_, &QTimer::timeout, this, &Recorder::refresh);
}

Recorder::~Recorder()
{
    interrupt();
}

std::function<void()> Recorder::lossHandler(std::uint64_t sessionId) const
{
    return [feed = feed_, sessionId] {
        if (auto job = feed->current.load(); job && job->sessionId() == sessionId)
            job->seal(CaptureError::SourceLost);
    };
}

Recorder::Tap Recorder::tap(std::uint64_t sessionId) const
{
    if (!ports_.writer)
        return {};
    return [feed = feed_, sessionId](const Observation& frame, const QImage& pixels) {
        if (auto job = feed->current.load(); job && job->sessionId() == sessionId) {
            try {
                job->offer(frame, pixels);
            } catch (...) {
                job->seal(CaptureError::Overload);
            }
        }
    };
}

bool Recorder::start(const Snapshot& source, Destination destination)
{
    if (busy())
        return false;
    state_ = {};
    state_.artifact.sessionId = source.id;
    state_.artifact.profile = destination.profile;
    if (!currentFrame(source, Clock::now()))
        state_.error = CaptureError::NoSource;
    else if (destination.profile != Profile::WebmVp8 || !encodable(source.latest->format))
        state_.error = CaptureError::Unsupported;
    else if (!ports_.storage || !ports_.writer)
        state_.error = CaptureError::Unavailable;
    if (state_.error != CaptureError::None) {
        state_.phase = CapturePhase::Failed;
        emit changed();
        return false;
    }
    state_.artifact.source = source.latest->format;
    state_.phase = CapturePhase::Checking;
    attempt_ = std::make_shared<Attempt>(state_, std::move(destination), ports_);
    feed_->current.store(attempt_);
    // A dedicated worker avoids starving a one-thread pool occupied by live preview.
    auto* worker = QThread::create([job = attempt_] { job->run(); });
    connect(worker, &QThread::finished, this, &Recorder::complete, Qt::QueuedConnection);
    connect(worker, &QThread::finished, worker, &QObject::deleteLater);
    worker->start();
    if (!worker->isRunning() && !worker->isFinished()) {
        feed_->current.store({});
        attempt_.reset();
        worker->deleteLater();
        state_.phase = CapturePhase::Failed;
        state_.error = CaptureError::Unavailable;
        emit changed();
        return false;
    }
    progress_.start();
    emit changed();
    return true;
}

void Recorder::stop()
{
    if (attempt_) {
        attempt_->seal(CaptureError::None);
        refresh();
    }
}

void Recorder::interrupt()
{
    if (attempt_)
        attempt_->seal(CaptureError::SourceLost);
}

void Recorder::refresh()
{
    if (!attempt_)
        return;
    auto snapshot = attempt_->snapshot();
    if (state_.phase == snapshot.phase && state_.artifact.frames == snapshot.artifact.frames &&
        state_.overdue == snapshot.overdue && state_.error == snapshot.error &&
        state_.spaceWarning == snapshot.spaceWarning)
        return;
    state_ = std::move(snapshot);
    emit changed();
}

void Recorder::complete()
{
    progress_.stop();
    feed_->current.store({});
    state_ = attempt_->snapshot();
    attempt_.reset();
    if (state_.phase == CapturePhase::Saved) {
        const auto artifact = state_.artifact;
        emit published(artifact);
    }
    emit changed();
    emit settled();
}
} // namespace gcs::video
