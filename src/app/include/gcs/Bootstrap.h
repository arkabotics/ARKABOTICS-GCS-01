#pragma once

#include <QtCore/QString>

class QQmlApplicationEngine;
class QQuickWindow;

namespace gcs
{

class SessionModel;

// Requires a fresh engine. The engine owns the returned window. Failure returns nullptr.
[[nodiscard]] QQuickWindow* loadMainWindow(QQmlApplicationEngine& engine, const QString& name,
                                           SessionModel* session = nullptr);

} // namespace gcs
