#include "Desktop.h"

#include <QtCore/QCommandLineParser>
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>
#include <QtQuick/QQuickWindow>

namespace gcs
{
std::optional<Desktop> Desktop::parse(const QCommandLineParser& parser)
{
    if (!parser.isSet("preview"))
        return Desktop{parser.isSet("desktop"), {}};
    if (parser.isSet("fullscreen") || parser.values("preview").size() != 1)
        return {};
    const auto name = parser.value("preview");
    for (const QSize size :
         {QSize(800, 480), QSize(1024, 600), QSize(1280, 720), QSize(1920, 1080)})
        if (name == QStringLiteral("%1x%2").arg(size.width()).arg(size.height()))
            return Desktop{true, size};
    return {};
}

void Desktop::configure(QQuickWindow& window) const
{
    if (!enabled)
        return;
    window.setProperty("desktopMode", true);
    if (preview.isValid()) {
        window.setProperty("fixedPreview", true);
        window.setMinimumSize(preview);
        window.setMaximumSize(preview);
        window.resize(preview);
        window.setTitle(QStringLiteral("%1  |  Preview %2 × %3 (logical)")
                            .arg(window.title())
                            .arg(preview.width())
                            .arg(preview.height()));
    }
    // One structured startup observation. Read the scene graph API only after initialization.
    QObject::connect(
        &window, &QQuickWindow::frameSwapped, &window,
        [&window, fixed = preview.isValid()] {
            QJsonObject event{
                {"event", "desktop.firstSwap"},
                {"preview", fixed},
                {"logicalWidth", window.width()},
                {"logicalHeight", window.height()},
                {"devicePixelRatio", window.devicePixelRatio()},
                {"graphicsApi", static_cast<int>(window.rendererInterface()->graphicsApi())}};
            qInfo().noquote() << QJsonDocument(event).toJson(QJsonDocument::Compact);
        },
        Qt::SingleShotConnection);
}
} // namespace gcs
