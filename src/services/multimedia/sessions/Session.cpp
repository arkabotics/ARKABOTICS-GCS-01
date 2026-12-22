#include <gcs/domain/media/SourcePolicy.h>
#include <gcs/media/Session.h>

#include <QtConcurrent/QtConcurrentRun>

#include <algorithm>
#include <mutex>
#include <utility>

namespace gcs::video
{
using namespace std::chrono_literals;

class Inbox final : public QObject
{
    Q_OBJECT
public:
    struct Frame {
        Observation metadata;
        QImage image;
    };

    void put(Frame frame)
    {
        bool wake = false;
        {
            std::lock_guard guard(lock_);
            // Swap so a retired native buffer is released outside the critical section.
            wake = latest_.image.isNull();
            std::swap(latest_, frame);
            ++received_;
            if (!wake)
                ++replaced_;
        }
        if (wake)
            emit available();
    }

    Frame take(Lifecycle& lifecycle)
    {
        std::lock_guard guard(lock_);
        lifecycle.totals(received_, replaced_);
        return std::exchange(latest_, {});
    }
signals:
    void available();

private:
    std::mutex lock_;
    Frame latest_;
    std::uint64_t received_{};
    std::uint64_t replaced_{};
};

Session::Session(std::shared_ptr<const Backend> backend, Display display, RecordingPorts ports,
                 QThreadPool* pool)
    : backend_(std::move(backend)), pool_(pool), display_(std::move(display)),
      recorder_(std::move(ports))
{
    connect(&recorder_, &Recorder::settled, this, [this] {
        if (!active())
            emit settled();
    });
    retry_.setSingleShot(true);
    connect(&retry_, &QTimer::timeout, this, [this] {
        if (network_ && !disconnecting_)
            start(*network_);
    });
    deadline_.setSingleShot(true);
    deadline_.setTimerType(Qt::PreciseTimer);
    connect(&deadline_, &QTimer::timeout, this, &Session::tick);
    connect(&worker_, &QFutureWatcher<Result>::finished, this, &Session::finish);
}

Session::~Session()
{
    cancel_.request_stop();
}

bool Session::select(Source source)
{
    if (recorder_.busy() || !valid(source) || next_ || state().phase == Phase::Stopping ||
        state().cleanupFailed)
        return false;
    retry_.stop();
    disconnecting_ = false;
    retries_ = 0;
    if (active()) {
        next_ = std::move(source);
        cancel();
    } else {
        start(std::move(source));
    }
    return true;
}

void Session::start(Source source)
{
    file_ = policy(source).seekable;
    position_ = -1;
    if (const auto* config = std::get_if<Network>(&source))
        network_.emplace(*config);
    else
        network_.reset();
    lifecycle_.open(Clock::now(), network_.has_value(), retries_);
    cancel_ = {};
    // Each open has a distinct sender. A queued notification cannot drain a new run.
    inbox_ = std::shared_ptr<Inbox>(new Inbox, [](Inbox* inbox) { inbox->deleteLater(); });
    connect(
        inbox_.get(), &Inbox::available, this,
        [this, id = state().id] {
            if (id == state().id && inbox_)
                drain();
        },
        Qt::QueuedConnection);
    worker_.setFuture(QtConcurrent::run(
        pool_, [backend = backend_, inbox = inbox_, tap = recorder_.tap(state().id),
                lost = recorder_.lossHandler(state().id), request = std::move(source),
                token = cancel_.get_token()] {
            try {
                const auto result = backend->run(
                    request,
                    [inbox, tap](Observation frame, QImage image) {
                        if (tap)
                            tap(frame, image);
                        inbox->put({std::move(frame), std::move(image)});
                    },
                    token, lost);
                if (std::holds_alternative<Network>(request) && !token.stop_requested())
                    lost();
                return result;
            } catch (...) {
                lost();
                return Result{{Error::BackendUnavailable, Stage::Input}, false};
            }
        }));
    schedule();
    emit changed();
}

void Session::stop()
{
    next_.reset();
    disconnecting_ = true;
    const bool pending = retry_.isActive();
    retry_.stop();
    if (!lifecycle_.active()) {
        recorder_.stop();
        lifecycle_.disconnect();
        emit changed();
        if (pending && !recorder_.busy())
            emit settled();
    } else
        cancel();
}

bool Session::startRecording(Destination destination)
{
    return recorder_.start(state(), std::move(destination));
}

void Session::setDisplay(Display display)
{
    if (display_)
        display_({});
    display_ = std::move(display);
    displayFailed_ = false;
}

void Session::outputFailed()
{
    if (recorder_.busy()) {
        setDisplay({});
        displayFailed_ = true;
        emit changed();
        return;
    }
    cancel({Error::OutputUnavailable, Stage::Display});
}

void Session::cancel(Failure reason)
{
    if (!lifecycle_.active() || cancel_.stop_requested())
        return;
    if (reason.code == Error::None && state().failure.code == Error::None)
        stopRecording();
    else
        recorder_.interrupt();
    lifecycle_.stop(Clock::now(), reason);
    cancel_.request_stop();
    if (display_)
        display_({});
    schedule();
    emit changed();
}

void Session::drain()
{
    auto frame = inbox_->take(lifecycle_);
    if (frame.image.isNull() || cancel_.stop_requested())
        return;
    const auto was = state().phase;
    if (!lifecycle_.receive(std::move(frame.metadata))) {
        cancel();
        return;
    }
    if (Clock::now() - state().latest->arrival >= frameExpiry) {
        tick();
        return;
    }
    if (display_)
        display_(std::move(frame.image));
    if (file_ && state().latest->pts) {
        const auto ms =
            std::chrono::duration_cast<std::chrono::milliseconds>(*state().latest->pts).count();
        if (position_ < 0 || ms >= position_ + 200 || ms < position_) {
            position_ = ms;
            emit positionChanged(ms);
        }
    }
    if (state().phase != was) {
        schedule();
        emit changed();
    }
}

void Session::schedule()
{
    deadline_.stop();
    if (const auto due = lifecycle_.deadline()) {
        deadline_.start(
            std::max(1ms, std::chrono::ceil<std::chrono::milliseconds>(*due - Clock::now())));
    }
}

void Session::tick()
{
    const auto before = state().phase;
    lifecycle_.check(Clock::now());
    if (state().phase == Phase::Stopping && !cancel_.stop_requested()) {
        cancel();
        return;
    }
    if (state().phase == Phase::Stalled) {
        if (network_)
            recorder_.interrupt();
        if (display_)
            display_({});
    }
    schedule();
    if (state().phase != before || state().overdue)
        emit changed();
}

void Session::finish()
{
    const auto result = worker_.result();
    drain();
    deadline_.stop();
    inbox_.reset();
    if (display_)
        display_({});
    lifecycle_.check(Clock::now());
    lifecycle_.released(result.failure, result.cleanupFailed);
    if (state().failure.code != Error::None)
        recorder_.interrupt();
    else
        recorder_.stop();
    if (next_ && !state().cleanupFailed) {
        auto replacement = std::move(*next_);
        next_.reset();
        start(std::move(replacement));
        return;
    }
    next_.reset();
    // No reconnect can race the old worker. Never reset the retry budget on a
    // single good frame, and never resume an interrupted recording.
    if (network_ && !disconnecting_ && !state().cleanupFailed && !state().overdue &&
        state().failure.retryable() && retries_ < network_->retries) {
        retry_.start(500 << retries_);
        ++retries_;
    }
    emit changed();
    if (!active())
        emit settled();
}
} // namespace gcs::video
#include "Session.moc"
