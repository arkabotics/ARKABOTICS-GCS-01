#include <gcs/Bootstrap.h>
#include <gcs/presentation/SessionModel.h>

#include <QtQml/QQmlApplicationEngine>
#include <QtQuick/QQuickWindow>

namespace gcs
{

QQuickWindow* loadMainWindow(QQmlApplicationEngine& engine, const QString& name,
                             SessionModel* session)
{
    if (!engine.rootObjects().isEmpty()) {
        qCritical("Cannot load the shell into an engine with existing roots");
        return nullptr;
    }

    QVariantMap properties{{QStringLiteral("applicationName"), name}};
    if (session) {
        QQmlEngine::setObjectOwnership(session, QQmlEngine::CppOwnership);
        properties.insert(QStringLiteral("session"), QVariant::fromValue(session));
    }
    engine.setInitialProperties(properties);
    // The module is linked into this process, so loading is synchronous.
    engine.loadFromModule("Arkabotics.Shell", "Main");
    const auto roots = engine.rootObjects();
    auto* window = roots.size() == 1 ? qobject_cast<QQuickWindow*>(roots.first()) : nullptr;
    if (!window) {
        qCritical("Arkabotics.Shell.Main did not create a single Qt Quick window");
    }
    return window;
}

} // namespace gcs
