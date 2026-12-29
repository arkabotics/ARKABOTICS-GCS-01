#pragma once
#include "MapStorage.h"
#include <QMapLibre/Map>
#include <QtCore/QElapsedTimer>
#include <QtNetwork/QNetworkAccessManager>
#include <QtNetwork/QNetworkReply>
#include <QtQuick/QQuickFramebufferObject>
#include <gcs/contracts/MapPerformance.h>
#include <gcs/contracts/RegionalMap.h>
#include <memory>

namespace gcs
{
class MapSurface final : public QQuickFramebufferObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantMap diagnostics READ diagnostics NOTIFY stateChanged FINAL)
    Q_PROPERTY(bool hasBackground READ hasBackground NOTIFY stateChanged FINAL)
    Q_PROPERTY(QString availability READ availability NOTIFY stateChanged FINAL)
    Q_PROPERTY(QString cacheInfo READ cacheInfo NOTIFY stateChanged FINAL)
    Q_PROPERTY(bool cacheOnly READ cacheOnly NOTIFY stateChanged FINAL)
    Q_PROPERTY(QString status READ status NOTIFY stateChanged FINAL)
    Q_PROPERTY(int attempts READ attempts NOTIFY stateChanged FINAL)
    Q_PROPERTY(bool failed READ failed NOTIFY stateChanged FINAL)
    Q_PROPERTY(bool canRetry READ canRetry NOTIFY stateChanged FINAL)
    Q_PROPERTY(QString scaleText READ scaleText NOTIFY projected FINAL)
    Q_PROPERTY(QString attribution MEMBER attribution_ CONSTANT FINAL)
    Q_PROPERTY(QVariantList paths READ paths NOTIFY projected FINAL)
    Q_PROPERTY(QPointF marker READ marker NOTIFY projected FINAL)
    Q_PROPERTY(double bearing READ bearing NOTIFY projected FINAL)
    Q_PROPERTY(bool showMarker READ showMarker NOTIFY projected FINAL)
    Q_PROPERTY(QString centerText READ centerText NOTIFY projected FINAL)
public:
    MapSurface(QQuickItem* host, MapStorage& storage, QMapLibre::Settings settings,
               QString attribution, int profile, bool detailed);
    ~MapSurface() override;
    QString availability() const;
    QString cacheInfo() const;
    QVariantMap diagnostics() const;
    bool hasBackground() const
    {
        return map_ && rendered_;
    }
    bool cacheOnly() const
    {
        return storage_.offlineRequested() || disconnected_;
    }
    Q_INVOKABLE void setCacheOnly(bool enabled);
    Renderer* createRenderer() const override;
    const std::shared_ptr<QMapLibre::Map>& map() const
    {
        return map_;
    }
    qreal pixelRatio() const;
    QString status() const;
    int attempts() const
    {
        return attempts_;
    }
    bool failed() const
    {
        return failed_;
    }
    bool canRetry() const
    {
        return failed_ && !retry_.isActive();
    }
    QString scaleText() const;
    QString centerText() const;
    QVariantList paths() const
    {
        return paths_;
    }
    QPointF marker() const
    {
        return marker_;
    }
    double bearing() const
    {
        return map_ ? map_->bearing() : 0.;
    }
    bool showMarker() const
    {
        return geoMarker_.isValid() && map_;
    }
    Q_INVOKABLE void gesture(QPointF delta, double factor, double angle, QPointF anchor);
    Q_INVOKABLE void north();
    Q_INVOKABLE void center();
    Q_INVOKABLE void retry();
    Q_INVOKABLE void track(const QVariant& marker, const QVariantList& paths);
signals:
    void stateChanged();
    void projected();

protected:
    void geometryChange(const QRectF& current, const QRectF& previous) override;
    void itemChange(ItemChange change, const ItemChangeData& data) override;

private:
    void start();
    void refreshNetwork();
    void checkEndpoint();
    maps::Availability availabilityState() const;
    void fail(const QString& reason);
    void framebufferFailed(int attempt);
    void project(bool geometry = true);
    void requestFrame();
    void moved();
    void retire();
    MapStorage& storage_;
    QMapLibre::Settings settings_;
    QString attribution_;
    maps::PerformanceBudget budget_;
    bool detailed_;
    QElapsedTimer opening_;
    qint64 loadMs_ = -1, renderRequests_{}, renderUpdates_{}, markerProjects_{}, trailProjects_{};
    QTimer frame_;
    bool cameraDirty_{};
    std::shared_ptr<QMapLibre::Map> map_;
    QTimer deadline_, retry_;
    QNetworkAccessManager network_;
    QNetworkReply* probe_{};
    bool disconnected_{}, reachable_{}, checked_{}, rendered_{};
    QString state_;
    int attempts_{}, retries_{};
    bool failed_{}, styleLoaded_{};
    QVariant geoMarker_;
    QVariantList geoPaths_, paths_;
    QPointF marker_;
};
} // namespace gcs
