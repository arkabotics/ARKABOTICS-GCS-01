#include "MapBackendInfo.h"

#include <QtCore/QCoreApplication>
#include <QtCore/QDir>
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>
#include <QtCore/QPluginLoader>

#include <QtQuick/QQuickWindow>

#include <cstdio>
#include <cstdlib>

namespace gcs
{
namespace
{
#ifdef GCS_MAP_MODULE
QObject* provider(QPluginLoader& loader)
{
    loader.setFileName(QDir(QCoreApplication::applicationDirPath())
                           .filePath(QStringLiteral("maps/" GCS_MAP_MODULE)));
    return loader.metaData().value(QStringLiteral("IID")) ==
                   QStringLiteral("org.arkabotics.gcs.MapProvider/3")
               ? loader.instance()
               : nullptr;
}
#endif
} // namespace
QQuickItem* MapBackend::open(QQuickItem* parent, int profile, bool detailed)
{
#ifdef GCS_MAP_MODULE
    if (parent && parent->window() &&
        parent->window()->rendererInterface()->graphicsApi() == QSGRendererInterface::OpenGL) {
        QPluginLoader loader;
        if (auto* module = provider(loader)) {
            QQuickItem* item = nullptr;
            QMetaObject::invokeMethod(module, "createView", Qt::DirectConnection,
                                      Q_RETURN_ARG(QQuickItem*, item), Q_ARG(QQuickItem*, parent),
                                      Q_ARG(int, profile), Q_ARG(bool, detailed));
            return item;
        }
    }
#else
    Q_UNUSED(parent)
    Q_UNUSED(profile)
    Q_UNUSED(detailed)
#endif
    return nullptr;
}

int reportMapBackend()
{
    QJsonObject info;
    int result = EXIT_SUCCESS;
#ifdef GCS_MAP_MODULE
    QPluginLoader loader;
    if (const auto* module = provider(loader))
        info = module->property("configuration").toJsonObject();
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
