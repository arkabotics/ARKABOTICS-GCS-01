#pragma once
#include <QtCore/QFutureWatcher>
#include <QtCore/QTimer>
#include <gcs/presentation/EventModel.h>
namespace gcs
{
class SessionModel;
class LiveModel;
class SettingsModel;
// GUI-owned coordinator. A single worker batch owns the store at a time.
class EventJournal final : public QObject
{
    Q_OBJECT
public:
    explicit EventJournal(EventStore store);
    EventModel& model()
    {
        return model_;
    }
    void observe(SessionModel& session, SettingsModel& settings, LiveModel* live);
    void shutdown();
    bool pending() const
    {
        return writing_ || !pending_.empty();
    }
    void record(EventCode code, Subsystem system, Severity severity = Severity::Info,
                std::optional<Milliseconds> elapsed = {});
signals:
    void settled();

private:
    void submit();
    void finished();
    EventStore store_;
    EventModel model_;
    QFutureWatcher<std::optional<Events>> watcher_;
    QTimer timer_;
    Events pending_;
    std::uint64_t sequence_{};
    int dropped_{};
    bool loading_{true}, writing_{}, closing_{};
};
} // namespace gcs
