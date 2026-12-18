#include <gcs/Bootstrap.h>
#include <gcs/application/PerformancePolicy.h>
#include <gcs/presentation/EventModel.h>
#include <gcs/presentation/LiveModel.h>
#include <gcs/presentation/SessionModel.h>
#include <gcs/presentation/SettingsModel.h>

#include <QtQml/QQmlApplicationEngine>
#include <QtQuick/QQuickWindow>

namespace gcs
{

std::optional<PerformanceProfile> parseProfile(QStringView name)
{
    return profileFromKey(name.toString().toStdString());
}

QQuickWindow* loadMainWindow(QQmlApplicationEngine& engine, const QString& name,
                             SessionModel* session, PerformanceProfile profile,
                             SettingsModel* settings, LiveModel* live, EventModel* events)
{
    if (!engine.rootObjects().isEmpty()) {
        qCritical("Cannot load the shell into an engine with existing roots");
        return nullptr;
    }

    const auto initial = configuration({profile, {}}, {});
    QVariantMap properties{{QStringLiteral("applicationName"), name},
                           {QStringLiteral("animationsEnabled"), initial.animations}};
    if (events) {
        QQmlEngine::setObjectOwnership(events, QQmlEngine::CppOwnership);
        properties.insert(QStringLiteral("journal"), QVariant::fromValue(events));
    }
    if (live) {
        QQmlEngine::setObjectOwnership(live, QQmlEngine::CppOwnership);
        properties.insert(QStringLiteral("live"), QVariant::fromValue(live));
    }
    if (settings) {
        QQmlEngine::setObjectOwnership(settings, QQmlEngine::CppOwnership);
        properties.insert(QStringLiteral("settings"), QVariant::fromValue(settings));
    }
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
        return nullptr;
    }
    // These are hints for a hidden window. Qt owns actual retention and reclamation.
    // Apply them before the scene graph starts, without forcing a graphics backend.
    window->setPersistentSceneGraph(initial.retention == Retention::Scene);
    window->setPersistentGraphics(initial.retention != Retention::Release);
    return window;
}

} // namespace gcs
