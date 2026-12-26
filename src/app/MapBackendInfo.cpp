#include "MapBackendInfo.h"

#include <QtCore/QCoreApplication>
#include <QtCore/QDir>
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>
#include <QtCore/QPluginLoader>

#include <cstdio>
#include <cstdlib>

namespace gcs
{
int reportMapBackend()
{
    QJsonObject info;
    int result = EXIT_SUCCESS;
#ifdef GCS_MAP_MODULE
    QPluginLoader loader(QDir(QCoreApplication::applicationDirPath())
                             .filePath(QStringLiteral("maps/" GCS_MAP_MODULE)));
    if (loader.metaData().value(QStringLiteral("IID")) ==
        QStringLiteral("org.arkabotics.gcs.MapProvider/1")) {
        if (const auto* provider = loader.instance())
            info = provider->property("configuration").toJsonObject();
    }
    if (info.isEmpty()) {
        info.insert(QStringLiteral("error"), loader.errorString());
        result = EXIT_FAILURE;
    }
    info.insert(QStringLiteral("status"), result == EXIT_SUCCESS ? "loaded" : "unavailable");
#else
    info.insert(QStringLiteral("status"), QStringLiteral("disabled"));
#endif
    std::puts(QJsonDocument(info).toJson(QJsonDocument::Compact).constData());
    return result;
}
} // namespace gcs
