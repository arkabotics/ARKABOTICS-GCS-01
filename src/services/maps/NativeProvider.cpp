#include <QMapLibre/Settings>
#include <QtCore/QJsonObject>
#include <QtCore/QObject>

namespace gcs
{
// Loading the module inspects the SDK without opening a database or fetching a style.
class NativeProvider final : public QObject
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID "org.arkabotics.gcs.MapProvider/1")
    Q_PROPERTY(QJsonObject configuration READ configuration CONSTANT)

public:
    NativeProvider()
    {
        settings_.setStyles(
            {QMapLibre::Style(QStringLiteral("https://tiles.openfreemap.org/styles/liberty"),
                              QStringLiteral("OpenFreeMap Liberty"))});
        settings_.setClientName(QStringLiteral("Arkabotics-GCS-01"));
        settings_.setCacheDatabaseMaximumSize(32U * 1024U * 1024U);
    }

    QJsonObject configuration() const
    {
        return {{QStringLiteral("sdkVersion"), QStringLiteral(GCS_MAP_SDK_VERSION)},
                {QStringLiteral("client"), settings_.clientName()},
                {QStringLiteral("cacheLimitBytes"),
                 static_cast<qint64>(settings_.cacheDatabaseMaximumSize())},
                {QStringLiteral("style"), settings_.styles().front().url}};
    }

private:
    QMapLibre::Settings settings_;
};
} // namespace gcs
#include "NativeProvider.moc"
