#include <gcs/DiagnosticsController.h>

#include <QtConcurrent/QtConcurrentRun>
#include <QtCore/QStandardPaths>
#include <QtCore/QSysInfo>
#include <QtGui/QMouseEvent>
#include <QtQuick/QQuickWindow>

namespace gcs
{
using video::Clock;
namespace
{
QString graphics(QQuickWindow& window)
{
    if (!window.isSceneGraphInitialized())
        return {};
    using enum QSGRendererInterface::GraphicsApi;
    switch (window.rendererInterface()->graphicsApi()) {
    case Software:
        return "Software";
    case OpenGL:
        return "OpenGL";
    case Vulkan:
        return "Vulkan";
    case OpenVG:
        return "OpenVG";
    case Null:
        return "Null";
    default:
        return {};
    }
}
} // namespace

DiagnosticsController::DiagnosticsController(LiveModel& live, video::Session& session,
                                             QString directory, bool createFolder, QString data)
    : live_(live), model_(*live.diagnostics()), session_(session), directory_(std::move(directory)),
      createFolder_(createFolder)
{
    if (data.isEmpty())
        data = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    if (!data.isEmpty())
        reports_ = data + "/Reports";
    connect(&model_, &DiagnosticsModel::toggleRequested, this, [this] {
        if (render_)
            stop();
        else if (!closing_ && !pending() && window_ && surface_)
            start();
    });
    connect(&model_, &DiagnosticsModel::sampleRequested, this, &DiagnosticsController::sample);
    connect(&model_, &DiagnosticsModel::exportRequested, this, &DiagnosticsController::save);
    connect(&timer_, &QTimer::timeout, this, &DiagnosticsController::sample);
    connect(&probe_, &QFutureWatcher<diag::Resources>::finished, this,
            &DiagnosticsController::finish);
    connect(&export_, &QFutureWatcher<diag::Export>::finished, this, [this] {
        exporting_ = false;
        const auto result = export_.result();
        model_.saved(false, result.path, result.error);
        emit settled();
    });
    update();
}

void DiagnosticsController::attach(QQuickWindow& window, video::Surface& surface)
{
    window_ = &window;
    surface_ = &surface;
    connect(&window, &QObject::destroyed, this, &DiagnosticsController::stop);
}

void DiagnosticsController::configure(Sampling sampling)
{
    const auto interval = sampling == Sampling::Manual      ? 0
                          : sampling == Sampling::OneSecond ? 1000
                                                            : 5000;
    if (interval == interval_)
        return;
    interval_ = interval;
    timer_.stop();
    if (render_ && interval_)
        timer_.start(interval_);
    update();
}

void DiagnosticsController::backend(const video::Capabilities& caps)
{
    if (!caps.initialized)
        return;
    environment_["backend"] = QString::fromStdString(caps.engine);
    environment_["hardwareFactories"] = caps.hardwareDecoderFactories;
    environment_["hardwareDecodePath"] = false;
    environment_["tracers"] = caps.activeTracers.empty()
                                  ? QStringLiteral("None")
                                  : QString::fromStdString(caps.activeTracers);
    if (render_)
        model_.publish(report_->samples(), environment_);
}

void DiagnosticsController::start()
{
    report_ = std::make_unique<diag::Report>(Clock::now());
    environment_["qt"] = qVersion();
    environment_["build"] = GCS_CONFIGURATION;
    environment_["architecture"] = QSysInfo::buildCpuArchitecture();
    environment_["platform"] = QSysInfo::kernelType();
    model_.saved(false);
    model_.publish({}, {});
    lastCapture_.clear();
    window_->installEventFilter(this);
    connectRender();
    connect(&session_, &video::Session::changed, this, &DiagnosticsController::sourceChanged);
    connect(&session_.recorder(), &video::Recorder::changed, this,
            &DiagnosticsController::recordingChanged);
    sourceChanged();
    recordingChanged();
    if (interval_)
        timer_.start(interval_);
    sample();
}

void DiagnosticsController::connectRender()
{
    disconnect(sync_);
    disconnect(swap_);
    sessionId_ = session_.state().id;
    lastSource_.clear();
    processing_ = std::make_unique<diag::Window>();
    render_ = std::make_shared<diag::RenderSampler>(surface_->textureCount());
    sync_ = connect(
        window_, &QQuickWindow::beforeSynchronizing, this,
        [sampler = render_] { sampler->synchronize(); }, Qt::DirectConnection);
    swap_ = connect(
        window_, &QQuickWindow::frameSwapped, this,
        [sampler = render_, textures = surface_->textureCounter()] {
            sampler->swap(Clock::now(), textures->load());
        },
        Qt::DirectConnection);
}

void DiagnosticsController::stop()
{
    if (!render_)
        return;
    timer_.stop();
    if (window_)
        window_->removeEventFilter(this);
    disconnect(sync_);
    disconnect(swap_);
    disconnect(&session_, &video::Session::changed, this, &DiagnosticsController::sourceChanged);
    disconnect(&session_.recorder(), &video::Recorder::changed, this,
               &DiagnosticsController::recordingChanged);
    render_.reset();
    processing_.reset();
    update();
}

void DiagnosticsController::shutdown()
{
    closing_ = true;
    stop();
}

bool DiagnosticsController::eventFilter(QObject*, QEvent* event)
{
    const auto type = event->type();
    if (render_ && (type == QEvent::TouchBegin || type == QEvent::KeyPress ||
                    (type == QEvent::MouseButtonPress &&
                     static_cast<QMouseEvent*>(event)->source() == Qt::MouseEventNotSynthesized)))
        render_->press(Clock::now());
    return false;
}

void DiagnosticsController::submitted(Clock::time_point arrival)
{
    if (processing_)
        processing_->add(arrival, Clock::now());
}

void DiagnosticsController::sourceChanged()
{
    const auto& state = session_.state();
    if (sessionId_ != state.id && window_ && surface_)
        connectRender();
    const QString phase = video::name(state.phase);
    QStringList failures;
    if (state.failure.code != video::Error::None)
        failures << QString("%1 / %2").arg(video::name(state.failure.stage),
                                           video::name(state.failure.code));
    if (state.cleanupFailed)
        failures << "cleanup failed";
    if (state.overdue)
        failures << "overdue";
    if (session_.displayFailed())
        failures << "display unavailable";
    const auto error = failures.join(", ");
    if (phase + error == lastSource_)
        return;
    lastSource_ = phase + error;
    report_->event(Clock::now(), state.id, "Source", phase, error);
    model_.log(report_->events());
}

void DiagnosticsController::recordingChanged()
{
    const auto& state = session_.recordingState();
    const QString phase = video::name(state.phase);
    QStringList failures;
    if (state.error != video::CaptureError::None)
        failures << video::name(state.error);
    if (state.overdue)
        failures << "overdue";
    if (state.cleanupFailed)
        failures << "cleanup failed";
    if (state.spaceWarning)
        failures << "low space";
    const auto error = failures.join(", ");
    if (phase + error == lastCapture_)
        return;
    lastCapture_ = phase + error;
    report_->event(Clock::now(), state.artifact.sessionId, "Recorder", phase, error);
    model_.log(report_->events());
}

void DiagnosticsController::sample()
{
    if (!render_ || probing_)
        return;
    probing_ = true;
    update();
    probe_.setFuture(QtConcurrent::run([directory = directory_, managed = createFolder_] {
        auto result = diag::probe();
        const auto bytes = video::diskAvailable(directory, managed);
        if (bytes >= 0)
            result.freeBytes = static_cast<diag::Count>(bytes);
        return result;
    }));
}

void DiagnosticsController::finish()
{
    probing_ = false;
    if (render_ && surface_ && window_) {
        environment_["renderer"] = graphics(*window_);
        environment_["samplingMs"] = interval_;
        const auto frames = render_->snapshot();
        report_->sample(Clock::now(), probe_.result(), session_.state(), session_.recordingState(),
                        *processing_, frames, surface_->isVisible() && window_->isExposed(),
                        live_.sourceLabel());
        model_.publish(report_->samples(), environment_);
    }
    update();
    emit settled();
}

void DiagnosticsController::save()
{
    if (closing_ || exporting_ || !report_ || report_->samples().isEmpty())
        return;
    exporting_ = true;
    model_.saved(true);
    auto document = report_->document(environment_);
    document["collectingAtExport"] = bool(render_);
    export_.setFuture(QtConcurrent::run(diag::writeReport, reports_, std::move(document)));
}

void DiagnosticsController::update()
{
    model_.status(bool(render_), interval_, probing_);
}
} // namespace gcs
