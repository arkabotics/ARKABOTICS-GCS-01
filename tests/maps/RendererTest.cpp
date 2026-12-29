#include <QMapLibre/Map>
#include <QtCore/QTemporaryDir>
#include <QtGui/QGuiApplication>
#include <QtGui/QOffscreenSurface>
#include <QtGui/QOpenGLContext>
#include <QtGui/QOpenGLFunctions>
#include <QtOpenGL/QOpenGLFramebufferObject>
#include <QtTest/QTest>

#include <cstdlib>

// Exercise the pinned native ABI with a local style and a known framebuffer pixel.
int main(int argc, char** argv)
{
    QGuiApplication app(argc, argv);
    QOpenGLContext context;
    if (!context.create()) {
        qWarning("No OpenGL context on this test display");
        return 77;
    }
    QOffscreenSurface surface;
    surface.setFormat(context.format());
    surface.create();
    if (!surface.isValid() || !context.makeCurrent(&surface)) {
        qWarning("Cannot make the offscreen surface current");
        return 77;
    }
    qInfo() << "GL renderer"
            << reinterpret_cast<const char*>(context.functions()->glGetString(GL_RENDERER));

    const QSize size{96, 64};
    QOpenGLFramebufferObject target(size, QOpenGLFramebufferObject::CombinedDepthStencil);
    QTemporaryDir storage;
    if (!target.isValid() || !target.bind() || !storage.isValid())
        return EXIT_FAILURE;
    QMapLibre::Settings settings;
    settings.setCacheDatabasePath(storage.filePath(QStringLiteral("cache.sqlite")));
    QMapLibre::Map map(nullptr, settings, size);
    map.setOpenGLFramebufferObject(target.handle(), size);
    map.setStyleJson(QStringLiteral(
        R"({"version":8,"sources":{},"layers":[{"id":"base","type":"background","paint":{"background-color":"#42805e"}}]})"));
    const QMapLibre::Coordinate location{12.01, 77.01};
    map.setCoordinateZoom(location, 12);
    const bool rendered = QTest::qWaitFor(
        [&] {
            map.render();
            return map.isFullyLoaded() &&
                   target.toImage().pixelColor(48, 32) == QColor(66, 128, 94);
        },
        5000);
    const auto center = map.pixelForCoordinate(location);
    map.setStyleJson(QStringLiteral(
        R"({"version":8,"sources":{},"layers":[{"id":"alternate","type":"background","paint":{"background-color":"#8c4860"}}]})"));
    const bool styleChanged = QTest::qWaitFor(
        [&] {
            map.render();
            return map.isFullyLoaded() && map.layerIds().contains(QStringLiteral("alternate")) &&
                   target.toImage().pixelColor(48, 32) == QColor(140, 72, 96);
        },
        5000);
    const auto afterStyle = map.pixelForCoordinate(location);
    map.destroyRenderer();
    if (!styleChanged || QLineF(center, afterStyle).length() > 0.1) {
        qCritical() << "Style replacement lost the rendered background or camera";
        return EXIT_FAILURE;
    }
    if (!rendered || QLineF(center, QPointF(48, 32)).length() > 0.1) {
        qCritical() << "Native render or projection failed" << rendered << center;
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
