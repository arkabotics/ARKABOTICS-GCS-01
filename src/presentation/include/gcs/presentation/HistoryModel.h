#pragma once
#include <QtCore/QElapsedTimer>
#include <QtCore/QPointF>
#include <QtCore/QPointer>
#include <QtCore/QTimer>
#include <gcs/presentation/SessionModel.h>

namespace gcs
{
// A short-lived projection owned by either the map or the timeline page.
class HistoryModel : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(gcs::SessionModel* session READ session WRITE setSession NOTIFY sessionChanged FINAL)
    Q_PROPERTY(
        bool trailEnabled READ trailEnabled WRITE setTrailEnabled NOTIFY trailEnabledChanged FINAL)
    Q_PROPERTY(bool table READ table WRITE setTable NOTIFY tableChanged FINAL)
    Q_PROPERTY(int mapProfile READ mapProfile WRITE setMapProfile NOTIFY mapProfileChanged FINAL)
    Q_PROPERTY(double heading READ heading NOTIFY changed FINAL)
    Q_PROPERTY(QVariantList paths READ paths NOTIFY changed FINAL)
    Q_PROPERTY(QVariantList geoPaths READ geoPaths NOTIFY changed FINAL)
    Q_PROPERTY(QVariant geoMarker READ geoMarker NOTIFY changed FINAL)
    Q_PROPERTY(QPointF marker READ marker NOTIFY changed FINAL)
    Q_PROPERTY(QString coordinate READ coordinate NOTIFY changed FINAL)
    Q_PROPERTY(QString message READ message NOTIFY changed FINAL)
    Q_PROPERTY(int duration READ duration NOTIFY changed FINAL)
    Q_PROPERTY(int position READ position NOTIFY changed FINAL)
    Q_PROPERTY(int page READ page NOTIFY changed FINAL)
    Q_PROPERTY(int pages READ pages NOTIFY changed FINAL)
    Q_PROPERTY(QVariantList rows READ rows NOTIFY changed FINAL)
public:
    explicit HistoryModel(QObject* parent = nullptr);
    int mapProfile() const
    {
        return mapProfile_;
    }
    void setMapProfile(int value);
    double heading() const
    {
        return heading_;
    }
    SessionModel* session() const
    {
        return session_;
    }
    void setSession(SessionModel* value);
    bool table() const
    {
        return table_;
    }
    void setTable(bool value);
    bool trailEnabled() const
    {
        return trailEnabled_;
    }
    void setTrailEnabled(bool value);
    QVariantList paths() const
    {
        return paths_;
    }
    QPointF marker() const
    {
        return marker_;
    }
    QVariantList geoPaths() const
    {
        return geoPaths_;
    }
    QVariant geoMarker() const
    {
        return geoMarker_;
    }
    QString coordinate() const
    {
        return coordinate_;
    }
    QString message() const
    {
        return message_;
    }
    int duration() const
    {
        return duration_;
    }
    int position() const
    {
        return position_;
    }
    int page() const
    {
        return page_;
    }
    int pages() const
    {
        return pages_;
    }
    QVariantList rows() const
    {
        return rows_;
    }
    Q_INVOKABLE void showPage(int index);
    Q_INVOKABLE void review(int index);
    Q_INVOKABLE void locate(int timeMs);
    static QPointF project(Position point);
signals:
    void sessionChanged();
    void mapProfileChanged();
    void tableChanged();
    void trailEnabledChanged();
    void changed();

private:
    void schedule();
    void update(bool force);
    QTimer coalesce_, refreshTrail_;
    QElapsedTimer published_, trailUpdated_;
    int mapProfile_ = -1;
    double heading_ = -1.;
    bool validPosition_{}, stale_{};
    QString liveState_;
    void draw(const FlightState& sample);
    QPointer<SessionModel> session_;
    bool table_{};
    bool trailEnabled_{true};
    std::uint64_t sessionId_{};
    int duration_{}, position_{}, page_{}, pages_{};
    Phase phase_ = Phase::Idle;
    QVariantList paths_, geoPaths_, rows_;
    QVariant geoMarker_;
    QPointF marker_{-1, -1};
    QString coordinate_, message_;
};
} // namespace gcs
