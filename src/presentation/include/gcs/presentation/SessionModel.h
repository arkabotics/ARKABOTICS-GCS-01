#pragma once

#include <gcs/contracts/Telemetry.h>

#include <QtCore/QObject>
#include <QtCore/QVariantMap>
#include <QtQml/qqmlregistration.h>

#include <cstdint>

namespace gcs
{

// GUI-thread projection. QML can request actions but cannot modify a snapshot.
class SessionModel : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(SessionModel)
    QML_UNCREATABLE("The composition root owns the session model")
    Q_PROPERTY(QString positionState READ positionState NOTIFY snapshotChanged FINAL)
    Q_PROPERTY(QString sourceLabel READ sourceLabel NOTIFY sourceChanged FINAL)
    Q_PROPERTY(QString sourceDetails READ sourceDetails NOTIFY sourceChanged FINAL)
    Q_PROPERTY(QString elapsedText READ elapsedText NOTIFY elapsedChanged FINAL)
    Q_PROPERTY(QString notice READ notice NOTIFY noticeChanged FINAL)
    Q_PROPERTY(QString altitude READ altitude NOTIFY readingsChanged FINAL)
    Q_PROPERTY(QString speed READ speed NOTIFY readingsChanged FINAL)
    Q_PROPERTY(QString heading READ heading NOTIFY readingsChanged FINAL)
    Q_PROPERTY(QString battery READ battery NOTIFY readingsChanged FINAL)
    Q_PROPERTY(QString errorText READ errorText NOTIFY snapshotChanged FINAL)
    Q_PROPERTY(QStringList health READ health NOTIFY healthChanged FINAL)
    Q_PROPERTY(QString phase READ phase NOTIFY phaseChanged FINAL)
    Q_PROPERTY(qint64 cursorMs READ cursorMs NOTIFY snapshotChanged FINAL)
    Q_PROPERTY(bool stale READ stale NOTIFY snapshotChanged FINAL)
    Q_PROPERTY(QVariantMap flight READ flight NOTIFY snapshotChanged FINAL)
    Q_PROPERTY(QVariantMap status READ status NOTIFY snapshotChanged FINAL)

public:
    [[nodiscard]] QString errorText() const;
    [[nodiscard]] QStringList health() const;
    [[nodiscard]] QString phase() const;
    [[nodiscard]] qint64 cursorMs() const
    {
        return snapshot_.status.cursor.count();
    }
    [[nodiscard]] bool stale() const
    {
        return vehicle_.validity == flight::PositionState::Stale || snapshot_.stale();
    }
    [[nodiscard]] QVariantMap flight() const;
    [[nodiscard]] QVariantMap status() const;

    [[nodiscard]] QString sourceLabel() const;
    [[nodiscard]] QString sourceDetails() const;
    [[nodiscard]] QString elapsedText() const;
    [[nodiscard]] QString notice() const;
    [[nodiscard]] QString altitude() const;
    [[nodiscard]] QString speed() const;
    [[nodiscard]] QString heading() const;
    [[nodiscard]] QString battery() const;

    QString positionState() const;
    QString lastKnown() const;
    void publishLive(const flight::VehiclePosition& view, MonotonicTime now,
                     std::uint64_t discarded = 0);
    void publish(const Snapshot& next);
    void setTimeline(Timeline timeline)
    {
        timeline_ = std::move(timeline);
    }
    [[nodiscard]] const Timeline& timeline() const
    {
        return timeline_;
    }
    [[nodiscard]] const Snapshot& snapshot() const
    {
        return snapshot_;
    }

signals:
    void playbackRequested();
    void reviewRequested(qint64 timeMs);
    void stopRequested();
    void actionRejected(const QString& reason);

    void sourceChanged();
    void readingsChanged();
    void noticeChanged();
    void elapsedChanged();
    void phaseChanged();
    void healthChanged();
    void snapshotChanged();

private:
    enum class Notice : std::uint8_t { None, Fault, Stale, Invalid, Diagnostics, Delayed };
    [[nodiscard]] static Notice noticeFor(const Snapshot& snapshot);

    Notice notice_ = Notice::None;
    Snapshot snapshot_;
    flight::VehiclePosition vehicle_;
    Timeline timeline_;
};

} // namespace gcs
