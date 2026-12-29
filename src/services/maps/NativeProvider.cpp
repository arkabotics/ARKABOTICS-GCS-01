#include "MapSurface.h"
#include <QtCore/QJsonObject>
#include <QtCore/QObject>
#include <QtCore/QUrl>

namespace gcs
{
// Loading the module inspects the SDK without opening a database or fetching a style.
class NativeProvider final : public QObject
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID "org.arkabotics.gcs.MapProvider/3")
    Q_PROPERTY(QJsonObject configuration READ configuration CONSTANT)

public:
    NativeProvider()
    {
        const QUrl url(qEnvironmentVariable(
            "GCS_MAP_STYLE_URL", QStringLiteral("https://tiles.openfreemap.org/styles/liberty")));
        const bool local =
            url.host() == "127.0.0.1" || url.host() == "::1" || url.host() == "localhost";
        const bool valid = url.isValid() && !url.host().isEmpty() && url.userInfo().isEmpty() &&
                           (url.scheme() == "https" || (local && url.scheme() == "http"));
        settings_.setContextMode(QMapLibre::Settings::SharedGLContext);
        settings_.setStyles({QMapLibre::Style(valid ? url.toString() : QString{},
                                              QStringLiteral("OpenFreeMap Liberty"))});
        settings_.setClientName(QStringLiteral("Arkabotics-GCS-01"));
        settings_.setClientVersion(QStringLiteral(GCS_MAP_CLIENT_VERSION));
        settings_.setCacheDatabaseMaximumSize(mapCacheLimit);
    }

    Q_INVOKABLE QQuickItem* createView(QQuickItem* host, int profile, bool detailed)
    {
        return new MapSurface(host, storage_, settings_, attribution_, profile, detailed);
    }

    QJsonObject configuration() const
    {
        return {{"provider", "openfreemap"},
                {"attribution", attribution_},
                {"renderer", "OpenGL"},
                {"persistentCache", true},
                {"cacheOnly", true},
                {"offlineRegionDownloads", false},
                {"cacheMonitorBytes", mapVolumeLimit},
                {QStringLiteral("sdkVersion"), QStringLiteral(GCS_MAP_SDK_VERSION)},
                {QStringLiteral("client"), settings_.clientName()},
                {QStringLiteral("cacheLimitBytes"),
                 static_cast<qint64>(settings_.cacheDatabaseMaximumSize())},
                {QStringLiteral("style"), settings_.styles().front().url}};
    }

private:
    MapStorage storage_{this};
    const QString attribution_ = QStringLiteral(
        "<a href='https://openfreemap.org/'>OpenFreeMap</a> · "
        "<a href='https://openmaptiles.org/'>© OpenMapTiles</a> · "
        "<a href='https://www.openstreetmap.org/copyright'>© OpenStreetMap contributors</a>");
    QMapLibre::Settings settings_;
};
} // namespace gcs
#include "NativeProvider.moc"
