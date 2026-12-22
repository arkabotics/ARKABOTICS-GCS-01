#include <gcs/SettingsController.h>
#include <gcs/infrastructure/Preferences.h>
#include <gcs/media/GStreamer.h>
#include <gcs/media/Session.h>
#include <gcs/media/Surface.h>

#include <QtConcurrent/QtConcurrentRun>
#include <QtCore/QCommandLineParser>
#include <QtCore/QDir>
#include <QtCore/QJsonArray>
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>
#include <QtCore/QStandardPaths>
#include <QtGui/QGuiApplication>
#include <QtQuick/QQuickWindow>

#include <cstdio>

namespace
{
using namespace gcs::video;

void print(const QJsonObject& object)
{
    const auto payload = QJsonDocument(object).toJson(QJsonDocument::Compact);
    std::puts(payload.constData());
}

QJsonObject report(const Snapshot& state)
{
    QJsonObject result{
        {"id", qint64(state.id)},
        {"phase", name(state.phase)},
        {"error", name(state.failure.code)},
        {"retryable", state.failure.retryable()},
        {"stage", state.failure.code == Error::None ? "none" : name(state.failure.stage)},
        {"cleanupFailed", state.cleanupFailed},
        {"overdue", state.overdue},
        {"received", qint64(state.received)},
        {"replaced", qint64(state.replaced)},
        {"delivered", qint64(state.delivered)}};
    if (state.latest) {
        using Ms = std::chrono::duration<double, std::milli>;
        const auto& format = state.latest->format;
        result["format"] = QJsonObject{{"width", format.width},
                                       {"height", format.height},
                                       {"fpsN", format.rateNumerator},
                                       {"fpsD", format.rateDenominator},
                                       {"layout", QString::fromStdString(format.layout)},
                                       {"parN", format.aspectWidth},
                                       {"parD", format.aspectHeight},
                                       {"stride", format.strideBytes},
                                       {"decoder", QString::fromStdString(format.decoder)},
                                       {"color", QString::fromStdString(format.colorimetry)}};
        if (state.latest->pts)
            result["lastPtsNs"] = qint64(state.latest->pts->count());
        result["firstSampleMs"] = Ms(*state.firstFrame).count();
        result["maxDeliveredGapMs"] = Ms(state.longestGap).count();
    }
    return result;
}

QJsonObject report(const CaptureState& state, int notifications)
{
    const auto& file = state.artifact;
    return {{"phase", name(state.phase)},
            {"error", name(state.error)},
            {"id", QString::fromStdString(file.id)},
            {"sourceSession", qint64(file.sessionId)},
            {"createdUtc", QString::fromStdString(file.createdUtc)},
            {"format", file.profile == Profile::WebmVp8 ? "webm-vp8" : "unsupported"},
            {"width", file.source.width},
            {"height", file.source.height},
            {"frameLimitReached", file.limitReached},
            {"frames", qint64(file.frames)},
            {"bytes", qint64(file.bytes)},
            {"durationMs",
             qint64(std::chrono::duration_cast<std::chrono::milliseconds>(file.duration).count())},
            {"pressure", name(state.pressure)},
            {"startMs", state.timings.start.count()},
            {"maxQueueAgeMs", state.timings.maxQueueAge.count()},
            {"maxPushMs", state.timings.maxPush.count()},
            {"drainMs", state.timings.drain.count()},
            {"sealMs", state.timings.seal.count()},
            {"verifyMs", state.timings.verify.count()},
            {"publishMs", state.timings.publish.count()},
            {"stopToPublicationMs", state.timings.stopToPublication.count()},
            {"stopToTerminalMs", state.timings.stopToTerminal.count()},
            {"peakQueueBytes", qint64(state.peakQueueBytes)},
            {"spaceWarning", state.spaceWarning},
            {"overdue", state.overdue},
            {"cleanupFailed", state.cleanupFailed},
            {"libraryNotifications", notifications}};
}

std::optional<Source> parse(const QCommandLineParser& args)
{
    if (args.isSet("rtsp")) {
        if (args.isSet("file") || args.isSet("camera") || args.values("rtsp").size() != 1)
            return {};
        return Network{args.value("rtsp").toStdString()};
    }
    if (args.isSet("file") && args.isSet("camera"))
        return {};
    if (args.isSet("file"))
        return Clip{QDir::fromNativeSeparators(args.value("file")).toStdString()};
    if (args.isSet("camera")) {
        bool ok{};
        const auto id = args.value("camera").toUInt(&ok);
        if (!ok)
            return {};
        return Camera{id};
    }
    return TestPattern{};
}
} // namespace

int main(int argc, char** argv)
{
    QGuiApplication app(argc, argv);
    app.setQuitOnLastWindowClosed(false);
    app.setOrganizationName(QStringLiteral("ARKABOTICS"));
    app.setApplicationName(QStringLiteral("ARKABOTICS GCS-01"));
    QCommandLineParser args;
    args.setApplicationDescription(
        "Local video engineering harness. Default source is a live test pattern.");
    args.addHelpOption();
    args.addOptions({{"file", "Trusted local VP8/WebM or H.264/MP4 fixture.", "path"},
                     {"rtsp", "Anonymous RTSP/H.264 endpoint without secrets.", "endpoint"},
                     {"camera", "Local raw camera index.", "index"},
                     {"capabilities", "Report factory inventory without opening a source."},
                     {"fullscreen", "Show the video probe fullscreen."},
                     {"duration-ms", "Stop after this many milliseconds of playback.", "ms"},
                     {"record-dir", "Dedicated existing local directory (absolute path).", "path"},
                     {"record-format", "Opt into lossy WebM/VP8 transcoding (webm-vp8).", "format"},
                     {"record-ms", "Stop recording separately after activation.", "ms"},
                     {"profile", "Override the saved shell profile.", "name"}});
    args.process(app);
    bool ok{};
    const auto duration = args.isSet("duration-ms") ? args.value("duration-ms").toInt(&ok) : 0;
    const auto source = parse(args);
    const bool record = args.isSet("record-dir");
    const auto recordTime = args.value("record-ms").toInt();
    const auto profile = gcs::profileFromKey(args.value("profile").toStdString());
    if (record != args.isSet("record-format") ||
        (args.isSet("record-ms") && (!record || recordTime <= 0)) || !source || !valid(*source) ||
        !args.positionalArguments().empty() || (args.isSet("profile") && !profile) ||
        (args.isSet("duration-ms") && (!ok || duration < 1)) ||
        args.optionNames().removeDuplicates() > 0 ||
        (args.isSet("capabilities") && args.optionNames().size() > 1)) {
        Snapshot rejected;
        rejected.phase = Phase::Failed;
        rejected.failure = {Error::InvalidRequest, Stage::Admission};
        print(report(rejected));
        return 2;
    }

    const auto backend = makeGStreamer();
    if (args.isSet("capabilities")) {
        QFutureWatcher<Capabilities> probe;
        QObject::connect(&probe, &QFutureWatcher<Capabilities>::finished, &app, [&] {
            const auto info = probe.result();
            print({{"engine", QString::fromStdString(info.engine)},
                   {"qt", qVersion()},
                   {"patternFactory", info.pattern},
                   {"webmVp8Factories", info.webmVp8},
                   {"rtspH264Factories", info.rtspH264},
                   {"mp4H264Factories", info.mp4H264},
#ifdef Q_OS_WIN
                   {"mfVideoSrcFactory", info.cameraAdapter},
#else
                   {"v4l2Factory", info.cameraAdapter},
#endif
                   {"acceleration", "unverified"},
                   {"hardwareDecoderFactories", info.hardwareDecoderFactories},
                   {"activeTracers", QString::fromStdString(info.activeTracers)},
                   {"webmRecordingFactories", info.webmRecording}});
            app.exit(info.initialized ? 0 : 1);
        });
        probe.setFuture(QtConcurrent::run([backend] { return backend->inspect(); }));
        return app.exec();
    }

    const auto config = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    gcs::SettingsController settings(
        std::make_shared<gcs::JsonSettings>(config.isEmpty() ? QString{}
                                                             : config + "/performance.json"),
        gcs::probeHardware);
    std::unique_ptr<QQuickWindow> window;
    std::unique_ptr<Session> session;
    QTimer limit;
    limit.setSingleShot(true);
    bool durationReached = false;
    limit.setTimerType(Qt::PreciseTimer);
    QTimer recordingLimit;
    recordingLimit.setSingleShot(true);
    recordingLimit.setTimerType(Qt::PreciseTimer);
    QJsonArray transitions;
    const auto origin = Clock::now();
    int notifications = 0;
    QObject::connect(&settings, &gcs::SettingsController::ready, &app, [&] {
        if (settings.effective().backend == gcs::Backend::Software)
            QQuickWindow::setSceneGraphBackend(QStringLiteral("software"));
        window = std::make_unique<QQuickWindow>();
        window->setColor(Qt::black);
        window->resize(1280, 720);
        settings.observeWindow(*window);
        auto* surface = new Surface(window->contentItem());
        const auto fit = [&, surface] { surface->setSize(window->size()); };
        fit();
        QObject::connect(window.get(), &QWindow::widthChanged, surface, fit);
        QObject::connect(window.get(), &QWindow::heightChanged, surface, fit);
        session = std::make_unique<Session>(
            backend,
            [&, surface](QImage image) {
                const auto& frame = session->state().latest;
                if (frame && !image.isNull())
                    surface->submit(std::move(image), frame->format.aspectWidth,
                                    frame->format.aspectHeight);
                else
                    surface->submit({});
            },
            RecordingPorts{localOutput, webmWriter});
        auto& recorder = session->recorder();
        QObject::connect(&recordingLimit, &QTimer::timeout, session.get(), &Session::stopRecording);
        QObject::connect(&recorder, &Recorder::published, &app, [&] { ++notifications; });
        QObject::connect(&recorder, &Recorder::changed, window.get(),
                         [&, started = false]() mutable {
                             const auto& status = session->recorder().state();
                             window->setTitle(QStringLiteral("GCS-01 / Recording %1 / %2 ms / %3")
                                                  .arg(QString::fromLatin1(name(status.phase)))
                                                  .arg(status.artifact.duration.count() / 1000000)
                                                  .arg(QString::fromLatin1(name(status.error))));
                             if (recordTime && !started && status.phase == CapturePhase::Active) {
                                 started = true;
                                 recordingLimit.start(recordTime);
                             }
                         });
        QObject::connect(surface, &Surface::outputFailed, session.get(), &Session::outputFailed,
                         Qt::QueuedConnection);
        QObject::connect(&limit, &QTimer::timeout, session.get(), [&] {
            durationReached = true;
            session->stop();
        });
        QObject::connect(&app, &QGuiApplication::lastWindowClosed, session.get(), &Session::stop);
        QObject::connect(
            session.get(), &Session::changed, window.get(), [&, timed = false]() mutable {
                const auto& state = session->state();
                if (std::holds_alternative<Network>(*source) && transitions.size() < 32) {
                    const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                        Clock::now() - origin);
                    transitions.append(QJsonObject{{"generation", qint64(state.id)},
                                                   {"phase", name(state.phase)},
                                                   {"atMs", qint64(ms.count())},
                                                   {"error", name(state.failure.code)}});
                }
                window->setTitle(QStringLiteral("GCS-01 / Video probe / ") +
                                 (state.overdue ? QStringLiteral("cleanup overdue")
                                                : QString::fromLatin1(name(state.phase))));
                if (!timed && state.phase == Phase::Running) {
                    timed = true;
                    if (duration)
                        limit.start(duration);
                    if (record) {
                        const auto codec = args.value("record-format") == "webm-vp8"
                                               ? Profile::WebmVp8
                                               : Profile::Unsupported;
                        const Destination request{
                            QDir::fromNativeSeparators(args.value("record-dir")).toStdString(),
                            codec};
                        if (!session->startRecording(request))
                            window->setTitle(
                                QStringLiteral("GCS-01 / Recording refused / ") +
                                QString::fromLatin1(name(session->recordingState().error)));
                    }
                }
            });
        QObject::connect(session.get(), &Session::settled, &app, [&, surface] {
            const auto& state = session->state();
            auto output = report(state);
            if (std::holds_alternative<Network>(*source)) {
                output["transitions"] = transitions;
                output["captureAgeMs"] = QJsonValue::Null;
                if (state.latest)
                    output["codec"] = "H.264";
            }
            output["source"] = std::holds_alternative<Network>(*source)  ? "rtsp"
                               : std::holds_alternative<Clip>(*source)   ? "file"
                               : std::holds_alternative<Camera>(*source) ? "camera"
                                                                         : "synthetic";
            output["textures"] = qint64(surface->textureCount());
            output["renderer"] = settings.model().hardware().value(3);
            output["platform"] = app.platformName();
            output["durationReached"] = durationReached;
            output["fullscreen"] = window->visibility() == QWindow::FullScreen;
            output["windowWidth"] = window->width();
            output["windowHeight"] = window->height();
            output["profile"] = settings.model().activeName();
            const auto& capture = session->recordingState();
            if (record)
                output["recording"] = report(capture, notifications);
            output["displayFailed"] = session->displayFailed();
            print(output);
            settings.shutdown();
            const bool saved =
                capture.phase == CapturePhase::Saved && notifications == 1 && !capture.overdue;
            const bool shown = !args.isSet("fullscreen") || output["fullscreen"].toBool();
            app.exit(shown && (!record || saved) && !session->displayFailed() &&
                             state.failure.code == Error::None && !state.overdue &&
                             surface->textureCount()
                         ? 0
                         : 1);
        });
        if (args.isSet("fullscreen"))
            window->showFullScreen();
        else
            window->show();
        if (!session->select(*source))
            app.exit(2);
    });
    settings.start(profile);
    return app.exec();
}
