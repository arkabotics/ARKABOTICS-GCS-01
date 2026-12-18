#include <QtConcurrent/QtConcurrentRun>
#include <algorithm>
#include <gcs/EventJournal.h>
#include <gcs/presentation/LiveModel.h>
#include <gcs/presentation/SessionModel.h>
#include <gcs/presentation/SettingsModel.h>
namespace gcs
{
EventJournal::EventJournal(EventStore store) : store_(std::move(store))
{
    timer_.setSingleShot(true);
    timer_.setInterval(300);
    connect(&timer_, &QTimer::timeout, this, &EventJournal::submit);
    connect(&watcher_, &QFutureWatcher<std::optional<Events>>::finished, this,
            &EventJournal::finished);
    connect(&model_, &EventModel::toggleRequested, this, [this] {
        const auto enabled = model_.enabled();
        if (enabled)
            record(EventCode::LogPaused, Subsystem::Diagnostics);
        model_.setEnabled(!enabled);
        if (!enabled)
            record(EventCode::LogResumed, Subsystem::Diagnostics);
    });
    model_.setStatus(store_ ? tr("Loading event history…")
                            : tr("Session only · Storage unavailable"));
    if (store_)
        submit();
    record(EventCode::Launch, Subsystem::Diagnostics);
}
void EventJournal::observe(SessionModel& session, SettingsModel& settings, LiveModel* live)
{
    connect(&session, &SessionModel::phaseChanged, this, [this, &session] {
        using enum EventCode;
        const auto& state = session.snapshot().status;
        const auto log = [&](EventCode code, Severity level = Severity::Info) {
            record(code, Subsystem::Source, level,
                   state.sessionId ? std::optional{state.cursor} : std::nullopt);
        };
        switch (state.phase) {
        case Phase::Loading:
            log(Loading);
            break;
        case Phase::Playing:
            log(Playing);
            break;
        case Phase::Paused:
            log(Paused);
            break;
        case Phase::Seeking:
            log(Seeking);
            break;
        case Phase::Failed:
            log(SourceFailure, Severity::Error);
            break;
        case Phase::Ended:
            log(Ended);
            break;
        case Phase::Idle:
            log(Stopped);
            break;
        case Phase::Stopping:
            break;
        }
    });
    connect(&session, &SessionModel::noticeChanged, this,
            [this, &session, warning = false]() mutable {
                const bool next = !session.notice().isEmpty() && !session.snapshot().fault;
                if (next != warning && session.snapshot().sample)
                    record(next ? EventCode::SourceWarning : EventCode::SourceRecovered,
                           Subsystem::Source, next ? Severity::Warning : Severity::Info,
                           session.snapshot().status.cursor);
                warning = next;
            });
    connect(&settings, &SettingsModel::effectiveChanged, this,
            [this] { record(EventCode::SettingsChanged, Subsystem::Diagnostics); });
    if (!live)
        return;
    connect(live, &LiveModel::sourceChanged, this, [this, live, last = 0]() mutable {
        const int state = live->sourceFault() || live->displayLost() ? -1 : live->running() ? 1 : 0;
        if (state != last && state != 0)
            record(state > 0 ? EventCode::VideoRunning : EventCode::VideoUnavailable,
                   Subsystem::Media, state > 0 ? Severity::Info : Severity::Error);
        last = state;
    });
    connect(live, &LiveModel::recordingChanged, this, [this, live, last = 0]() mutable {
        const int state = live->recordFailed() ? -1 : live->recording() ? 1 : 0;
        if (state != last && state != 0)
            record(state > 0 ? EventCode::RecordingStarted : EventCode::RecordingFailed,
                   Subsystem::Media, state > 0 ? Severity::Info : Severity::Error);
        last = state;
    });
    connect(live->library(), &LibraryModel::published, this,
            [this] { record(EventCode::RecordingSaved, Subsystem::Media); });
    connect(live, &LiveModel::storageChanged, this, [this, live, warning = false]() mutable {
        const bool next = !live->storageMessage().isEmpty();
        if (next && !warning)
            record(EventCode::StorageWarning, Subsystem::Storage, Severity::Warning);
        warning = next;
    });
}

void EventJournal::record(EventCode code, Subsystem system, Severity level,
                          std::optional<Milliseconds> elapsed)
{
    if (closing_ || !model_.enabled())
        return;
    HistoricalEvent entry{
        ++sequence_,
        std::chrono::time_point_cast<Milliseconds>(std::chrono::system_clock::now()),
        {},
        elapsed,
        level,
        system,
        static_cast<std::uint32_t>(code)};
    model_.append(entry);
    if (!store_)
        return;
    if (pending_.size() >= (level == Severity::Error ? 512U : 480U)) {
        model_.setStatus(tr("Incomplete · %1 writes dropped").arg(++dropped_));
        if (level != Severity::Error)
            return;
        auto low = std::find_if(pending_.begin(), pending_.end(),
                                [](const auto& e) { return e.severity != Severity::Error; });
        if (low == pending_.end())
            return;
        pending_.erase(low);
    }
    pending_.push_back(entry);
    if (!writing_ && !timer_.isActive())
        timer_.start();
}

void EventJournal::submit()
{
    if (!store_ || writing_ || (!loading_ && pending_.empty()))
        return;
    const auto count =
        static_cast<Events::difference_type>(std::min<std::size_t>(pending_.size(), 64));
    Events batch(pending_.begin(), pending_.begin() + count);
    pending_.erase(pending_.begin(), pending_.begin() + count);
    writing_ = true;
    watcher_.setFuture(
        QtConcurrent::run([store = store_, batch = std::move(batch)]() -> std::optional<Events> {
            try {
                return store(batch);
            } catch (...) {
                return {};
            }
        }));
}
void EventJournal::finished()
{
    writing_ = false;
    auto result = watcher_.future().takeResult();
    if (!result) {
        store_ = {};
        pending_.clear();
        model_.setStatus(tr("History incomplete · Storage failed · Session only"));
        qWarning("Event history storage unavailable");
    } else if (loading_) {
        model_.restore(std::move(*result));
        if (!dropped_)
            model_.setStatus(tr("Local history · Latest %1 events").arg(retainedEvents));
    }
    loading_ = false;
    if (!pending_.empty())
        submit();
    else
        emit settled();
}
void EventJournal::shutdown()
{
    closing_ = true;
    timer_.stop();
    submit();
}
} // namespace gcs
