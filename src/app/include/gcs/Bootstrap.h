#pragma once

#include <QtCore/QString>
#include <QtCore/QStringView>
#include <gcs/domain/Performance.h>

#include <cstdint>
#include <optional>

class QQmlApplicationEngine;
class QQuickWindow;

namespace gcs
{

class SessionModel;

class SettingsModel;
class LiveModel;
class EventModel;

[[nodiscard]] std::optional<PerformanceProfile> parseProfile(QStringView name);

// Requires a fresh engine. The engine owns the returned window. Failure returns nullptr.
[[nodiscard]] QQuickWindow*
loadMainWindow(QQmlApplicationEngine& engine, const QString& name, SessionModel* session = nullptr,
               PerformanceProfile profile = PerformanceProfile::Balanced,
               SettingsModel* settings = nullptr, LiveModel* live = nullptr,
               EventModel* events = nullptr);

} // namespace gcs
