#pragma once
#include "MapStorage.h"
#include <QMapLibre/Map>
#include <QtQuick/QQuickFramebufferObject>
#include <memory>

namespace gcs
{
class MapSurface final : public QQuickFramebufferObject
{
    Q_OBJECT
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
               QString attribution, bool detailed);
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
    void fail(const QString& reason);
    void framebufferFailed(int attempt);
    void project();
    void moved();
    void retire();
    MapStorage& storage_;
    QMapLibre::Settings settings_;
    QString attribution_;
    bool detailed_;
    std::shared_ptr<QMapLibre::Map> map_;
    QTimer deadline_, retry_;
    QString state_;
    int attempts_{}, retries_{};
    bool failed_{}, styleLoaded_{};
    QVariant geoMarker_;
    QVariantList geoPaths_, paths_;
    QPointF marker_;
};
} // namespace gcs
