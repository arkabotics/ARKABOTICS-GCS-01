#include <QtCore/QDateTime>
#include <QtCore/QTimeZone>
#include <algorithm>
#include <gcs/presentation/EventModel.h>
namespace gcs
{
namespace
{
constexpr int pageSize = 20;
QString title(std::uint32_t code)
{
    using enum EventCode;
    switch (static_cast<EventCode>(code)) {
    case Launch:
        return EventModel::tr("Application started");
    case Loading:
        return EventModel::tr("Opening telemetry");
    case Playing:
        return EventModel::tr("Telemetry playing");
    case Paused:
        return EventModel::tr("Telemetry paused");
    case Seeking:
        return EventModel::tr("Review position changed");
    case Ended:
        return EventModel::tr("End of telemetry");
    case Stopped:
        return EventModel::tr("Telemetry stopped");
    case SourceFailure:
        return EventModel::tr("Telemetry failed");
    case VideoRunning:
        return EventModel::tr("Video running");
    case VideoUnavailable:
        return EventModel::tr("Video unavailable");
    case RecordingStarted:
        return EventModel::tr("Recording started");
    case RecordingFailed:
        return EventModel::tr("Recording failure");
    case RecordingSaved:
        return EventModel::tr("Recording published");
    case StorageWarning:
        return EventModel::tr("Check recording storage");
    case SourceWarning:
        return EventModel::tr("Telemetry warning");
    case SourceRecovered:
        return EventModel::tr("Telemetry warning cleared");
    case SettingsChanged:
        return EventModel::tr("Performance configuration changed");
    case LogPaused:
        return EventModel::tr("Event collection paused");
    case LogResumed:
        return EventModel::tr("Event collection resumed");
    }
    return EventModel::tr("Unknown event");
}
} // namespace
void EventModel::append(const HistoricalEvent& entry)
{
    if (events_.size() >= retainedEvents)
        events_.erase(events_.begin());
    events_.push_back(entry);
    if (page_ > 0)
        page_ = std::min(page_, std::max(0, pages() - 1));
    emit changed();
}
void EventModel::restore(Events previous)
{
    previous.insert(previous.end(), events_.begin(), events_.end());
    if (previous.size() > retainedEvents)
        previous.erase(previous.begin(), previous.end() - retainedEvents);
    events_ = std::move(previous);
    emit changed();
}
void EventModel::setStatus(QString message)
{
    status_ = std::move(message);
    emit changed();
}
void EventModel::setEnabled(bool value)
{
    enabled_ = value;
    emit changed();
}
bool EventModel::matches(const HistoricalEvent& event) const
{
    return event.recordedAt >= since_ && static_cast<int>(event.severity) >= severity_;
}
void EventModel::filter(int severity, int minutes)
{
    severity_ = std::clamp(severity, 0, 2);
    since_ = minutes > 0
                 ? std::chrono::time_point_cast<Milliseconds>(std::chrono::system_clock::now()) -
                       std::chrono::minutes(std::min(minutes, 1440))
                 : UtcTime{};
    page_ = 0;
    emit changed();
}
void EventModel::showPage(int page)
{
    if (page < 0 || page >= pages())
        return;
    page_ = page;
    emit changed();
}
int EventModel::pages() const
{
    const auto count =
        std::count_if(events_.begin(), events_.end(), [this](const auto& e) { return matches(e); });
    return (static_cast<int>(count) + pageSize - 1) / pageSize;
}
QVariantList EventModel::entries() const
{
    QVariantList rows;
    int skip = page_ * pageSize;
    for (auto it = events_.rbegin(); it != events_.rend() && rows.size() < pageSize; ++it) {
        if (!matches(*it))
            continue;
        if (skip > 0) {
            --skip;
            continue;
        }
        const auto utc = QDateTime::fromMSecsSinceEpoch(it->recordedAt.time_since_epoch().count(),
                                                        QTimeZone::UTC);
        rows.append(QVariantMap{
            {"time", utc.toString("yyyy-MM-dd  HH:mm:ss")},
            {"title", title(it->code)},
            {"severity", static_cast<int>(it->severity)},
            {"offset", it->sessionTime ? tr("%1 ms").arg(it->sessionTime->count()) : QString{}}});
    }
    return rows;
}
} // namespace gcs
