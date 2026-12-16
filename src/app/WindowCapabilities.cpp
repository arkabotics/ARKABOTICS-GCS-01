#include <gcs/SettingsController.h>

#include <QtGui/QScreen>
#include <QtQuick/QQuickWindow>
#include <QtQuick/QSGRendererInterface>

namespace gcs
{
namespace
{
Renderer rendererFor(QSGRendererInterface::GraphicsApi api)
{
    switch (api) {
    case QSGRendererInterface::Software:
        return Renderer::Software;
    case QSGRendererInterface::OpenGL:
        return Renderer::OpenGL;
    case QSGRendererInterface::Vulkan:
        return Renderer::Vulkan;
    case QSGRendererInterface::Metal:
        return Renderer::Metal;
    case QSGRendererInterface::Direct3D11:
        return Renderer::Direct3D11;
    case QSGRendererInterface::Direct3D12:
        return Renderer::Direct3D12;
    case QSGRendererInterface::OpenVG:
        return Renderer::OpenVG;
    case QSGRendererInterface::Null:
        return Renderer::Null;
    default:
        return Renderer::Unknown;
    }
}
} // namespace

void SettingsController::observeRenderer(Renderer renderer)
{
    hardware_.renderer = renderer;
    // A graphics API can also be backed by a software rasterizer.
    hardware_.acceleration = renderer == Renderer::Software || renderer == Renderer::Null
                                 ? Support::Unsupported
                                 : Support::Unknown;
    if (!observed_) {
        observed_ = true;
        recommendation_ = recommend(hardware_);
    }
    model_.publishHardware(hardware_);
    publish();
}

void SettingsController::observeWindow(QQuickWindow& window)
{
    const auto display = [this](QScreen* screen) {
        hardware_.displayWidth =
            screen ? qRound(screen->size().width() * screen->devicePixelRatio()) : 0;
        hardware_.displayHeight =
            screen ? qRound(screen->size().height() * screen->devicePixelRatio()) : 0;
        hardware_.refreshHz.reset();
        if (screen && screen->refreshRate() > 0)
            hardware_.refreshHz = screen->refreshRate();
        model_.publishHardware(hardware_);
    };
    // Follow display mode changes without polling or retaining a previous screen.
    auto followScreen = [this, display, geometry = QMetaObject::Connection{},
                         rate = QMetaObject::Connection{}](QScreen* screen) mutable {
        disconnect(geometry);
        disconnect(rate);
        display(screen);
        if (screen) {
            const auto updateDisplay = [screen, display] { display(screen); };
            geometry = connect(screen, &QScreen::geometryChanged, this, updateDisplay);
            rate = connect(screen, &QScreen::refreshRateChanged, this, updateDisplay);
        }
    };
    followScreen(window.screen());
    connect(&window, &QWindow::screenChanged, this, followScreen);
    // Only read the public renderer API after initialization. Use the window as
    // receiver context so delayed work is discarded when its engine closes.
    connect(
        &window, &QQuickWindow::sceneGraphInitialized, &window,
        [this, &window] {
            observeRenderer(rendererFor(window.rendererInterface()->graphicsApi()));
        },
        Qt::QueuedConnection);
    const auto update = [this, &window] {
        window.setPersistentSceneGraph(effective_.retention == Retention::Scene);
        window.setPersistentGraphics(effective_.retention != Retention::Release);
    };
    update();
    connect(this, &SettingsController::configurationChanged, &window, update);
}
} // namespace gcs
