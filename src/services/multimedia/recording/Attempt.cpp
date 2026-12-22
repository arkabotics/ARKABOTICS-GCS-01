#include "Attempt.h"

#include <QtCore/QDateTime>
#include <QtCore/QUuid>

#include <algorithm>
#include <vector>

namespace gcs::video
{
using namespace std::chrono_literals;

Attempt::Attempt(CaptureState initial, Destination destination, RecordingPorts ports)
    : destination_(std::move(destination)), ports_(std::move(ports)),
      format_(initial.artifact.source),
      bytes_(static_cast<std::uint64_t>(format_.width) * static_cast<unsigned>(format_.height) * 4),
      capacity_(std::min<std::uint64_t>(32, queueBytes / bytes_)), state_(std::move(initial))
{
}

void Attempt::sealLocked(CaptureError error, Pressure cause)
{
    if (!sealed_) {
        sealed_ = true;
        stopped_ = Clock::now();
        state_.phase = CapturePhase::Draining;
        ready_.notify_one();
    }
    if (state_.error == CaptureError::None) {
        state_.error = error;
        state_.pressure = cause;
    }
}

void Attempt::seal(CaptureError error)
{
    std::lock_guard guard(mutex_);
    if (!sealed_)
        sealLocked(error, error == CaptureError::Overload ? Pressure::Allocation : Pressure::None);
}

void Attempt::checkDeadlines()
{
    if (state_.phase == CapturePhase::Saved || state_.phase == CapturePhase::Cancelled ||
        state_.phase == CapturePhase::Failed || state_.phase == CapturePhase::Incomplete)
        return;
    const auto now = Clock::now();
    if (sealed_ && now - stopped_ > 3s)
        state_.overdue = true;
    if (pushing_ && now - pushStart_ >= 500ms)
        sealLocked(CaptureError::Overload, Pressure::Push);
    else if (count_ && now - queue_[head_].arrival >= 500ms)
        sealLocked(CaptureError::Overload, Pressure::QueueAge);
    if (!sealed_ && state_.phase == CapturePhase::Armed && now - armed_ >= 2s)
        sealLocked(CaptureError::Timing);
}

CaptureState Attempt::snapshot()
{
    std::lock_guard guard(mutex_);
    checkDeadlines();
    return state_;
}

void Attempt::offer(const Observation& frame, const QImage& image)
{
    {
        std::lock_guard guard(mutex_);
        if (sealed_ || state_.phase == CapturePhase::Checking)
            return;
        checkDeadlines();
        if (sealed_)
            return;
        if (live_->load() >= capacity_) {
            sealLocked(CaptureError::Overload, Pressure::Slots);
            return;
        }
        if (frame.format != format_ || image.width() != format_.width ||
            image.height() != format_.height || image.format() != QImage::Format_RGB32) {
            sealLocked(CaptureError::Unsupported);
            return;
        }
        if (!frame.pts || frame.pts->count() < 0 ||
            (origin_ &&
             (*frame.pts <= last_ || *frame.pts - last_ > framePeriod(format_) * 3 / 2))) {
            sealLocked(CaptureError::Timing);
            return;
        }
    }
    // One serialized producer. Never retain a lease on a shared decoder or camera pool.
    auto owned = std::make_unique<RecordingFrame>(image, live_);
    std::lock_guard guard(mutex_);
    if (sealed_)
        return;
    if (owned->pixels.isNull() ||
        static_cast<std::uint64_t>(owned->pixels.sizeInBytes()) != bytes_) {
        sealLocked(CaptureError::Overload, Pressure::Allocation);
        return;
    }
    if (!origin_) {
        origin_ = frame.pts;
        state_.timings.start = Clock::now() - requested_;
    }
    last_ = *frame.pts;
    const auto relative = last_ - *origin_;
    state_.peakQueueBytes = std::max(state_.peakQueueBytes, owned->occupancy * bytes_);
    queue_[(head_ + count_) % queue_.size()] = {std::move(owned), relative, frame.arrival};
    ++count_;
    state_.phase = CapturePhase::Active;
    state_.artifact.duration = relative + framePeriod(format_);
    if (++state_.artifact.frames == maxFrames) {
        state_.artifact.limitReached = true;
        sealLocked(CaptureError::None);
    }
    ready_.notify_one();
}

bool Attempt::take(Entry& entry)
{
    std::unique_lock lock(mutex_);
    if (!origin_)
        ready_.wait_until(lock, armed_ + 2s, [this] { return sealed_ || count_; });
    else
        ready_.wait(lock, [this] { return sealed_ || count_; });
    checkDeadlines();
    if (!count_ || state_.error != CaptureError::None)
        return false;
    entry = std::move(queue_[head_]);
    head_ = (head_ + 1) % queue_.size();
    --count_;
    pushing_ = true;
    pushStart_ = entry.arrival;
    state_.timings.maxQueueAge =
        std::max(state_.timings.maxQueueAge, CaptureTimings::Ms(Clock::now() - entry.arrival));
    return true;
}

CaptureError Attempt::write(Output& output, Writer& writer)
{
    {
        std::lock_guard guard(mutex_);
        if (sealed_)
            return CaptureError::Cancelled;
    }
    const auto opened = writer.open(output, format_, [this](CaptureError error) {
        // A sink error can race an ordinary Stop. Never discard it while draining.
        std::lock_guard guard(mutex_);
        sealLocked(error, error == CaptureError::Overload ? Pressure::Credit : Pressure::None);
    });
    if (opened != CaptureError::None)
        return opened;
    {
        std::lock_guard guard(mutex_);
        if (!sealed_) {
            state_.phase = CapturePhase::Armed;
            armed_ = Clock::now();
        }
    }
    std::vector<std::chrono::nanoseconds> timeline;
    timeline.reserve(maxFrames);
    Entry frame;
    while (take(frame)) {
        const auto begin = Clock::now();
        const auto error = writer.push(std::move(frame.frame), frame.pts);
        const auto warning = output.warning();
        {
            std::lock_guard guard(mutex_);
            checkDeadlines();
            pushing_ = false;
            state_.timings.maxPush =
                std::max(state_.timings.maxPush, CaptureTimings::Ms(Clock::now() - begin));
            state_.spaceWarning = state_.spaceWarning || warning;
            if (error != CaptureError::None)
                sealLocked(error,
                           error == CaptureError::Overload ? Pressure::Push : Pressure::None);
        }
        if (error != CaptureError::None)
            break;
        timeline.push_back(frame.pts);
    }
    const auto finalized = writer.finish();
    {
        std::lock_guard guard(mutex_);
        if (state_.error != CaptureError::None)
            return state_.error;
        if (finalized != CaptureError::None)
            return finalized;
        if (timeline.empty())
            return CaptureError::Cancelled;
        if (timeline.size() != state_.artifact.frames)
            return CaptureError::Validation;
        state_.timings.drain = Clock::now() - stopped_;
    }
    const auto closing = Clock::now();
    std::uint64_t size{};
    if (const auto error = output.seal(size); error != CaptureError::None)
        return error;
    const auto verifying = Clock::now();
    {
        std::lock_guard guard(mutex_);
        state_.timings.seal = verifying - closing;
        state_.phase = CapturePhase::Verifying;
    }
    const auto verified = writer.verify(output.descriptor(), format_, timeline);
    const auto publishing = Clock::now();
    {
        std::lock_guard guard(mutex_);
        state_.timings.verify = publishing - verifying;
    }
    if (!verified)
        return CaptureError::Validation;
    const auto published = output.publish();
    const auto completed = Clock::now();
    const auto identity = output.publishedIdentity();
    std::lock_guard guard(mutex_);
    state_.timings.publish = completed - publishing;
    if (published == CaptureError::None) {
        if (!size || identity.empty())
            return CaptureError::Publication;
        state_.timings.stopToPublication = completed - stopped_;
        state_.artifact.bytes = size;
        state_.artifact.identity = identity;
    }
    return published;
}

void Attempt::finish(CaptureError error, bool cleanupFailed)
{
    std::lock_guard guard(mutex_);
    sealLocked(error);
    state_.timings.stopToTerminal = Clock::now() - stopped_;
    state_.overdue |= state_.timings.stopToTerminal > 3s;
    state_.cleanupFailed = cleanupFailed;
    if (state_.error == CaptureError::None && !cleanupFailed && state_.artifact.bytes)
        state_.phase = CapturePhase::Saved;
    else if (state_.artifact.frames || cleanupFailed)
        state_.phase = CapturePhase::Incomplete;
    else if (state_.error == CaptureError::Cancelled)
        state_.phase = CapturePhase::Cancelled;
    else
        state_.phase = CapturePhase::Failed;
}

void Attempt::run()
{
    try {
        const auto id = QUuid::createUuid().toString(QUuid::WithoutBraces).toStdString();
        {
            std::lock_guard guard(mutex_);
            state_.artifact.id = id;
            state_.artifact.createdUtc =
                QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs).toStdString();
        }
        auto output = ports_.storage();
        auto writer = ports_.writer();
        if (!output || !writer) {
            finish(CaptureError::Unavailable, false);
            return;
        }
        auto result = output->prepare(destination_, id);
        if (result == CaptureError::None)
            result = write(*output, *writer);
        writer.reset();
        const bool cleanupFailed = result != CaptureError::None && !output->abandon();
        output.reset();
        finish(result, cleanupFailed);
    } catch (...) {
        finish(CaptureError::Write, true);
    }
}
} // namespace gcs::video
