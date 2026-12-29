#include "Desktop.h"
#include "MapBackendInfo.h"
#include <gcs/Bootstrap.h>
#ifdef GCS_LIVE_VIEW
#include <gcs/LiveController.h>
#endif
#include <gcs/EventJournal.h>
#include <gcs/PositionBridge.h>
#include <gcs/SessionRunner.h>
#include <gcs/SettingsController.h>
#include <gcs/infrastructure/EventStore.h>
#include <gcs/infrastructure/LocalRecording.h>
#include <gcs/infrastructure/Preferences.h>
#include <gcs/services/Recording.h>
#include <gcs/services/Simulation.h>

#include <QtCore/QCommandLineParser>
#include <QtCore/QDir>
#include <QtCore/QStandardPaths>
#include <QtCore/QTimer>
#include <QtGui/QGuiApplication>
#include <QtQml/QQmlApplicationEngine>
#ifdef QT_QML_DEBUG
#include <QtQml/QQmlDebuggingEnabler>
#endif
#include <QtQuick/QQuickWindow>

#include <chrono>
#include <cstdlib>

namespace
{
std::unique_ptr<gcs::Source> selectedSource(const QCommandLineParser& parser, bool desktop)
{
    if (parser.isSet("recording")) {
        if (parser.isSet("scenario") || parser.isSet("seed")) {
            return {};
        }
        return std::make_unique<gcs::Recording>(
            [path = parser.value("recording")](const std::stop_token& stop) {
                return gcs::readLocalRecording(path, stop);
            });
    }

    bool ok = false;
    const auto seed = parser.value("seed").toUInt(&ok);
    const auto name =
        desktop && !parser.isSet("scenario") ? QStringLiteral("normal") : parser.value("scenario");
    for (const auto& scenario : gcs::scenarios) {
        if (ok && name == QString::fromLatin1(scenario.name.data())) {
            return std::make_unique<gcs::Simulation>(scenario.id, seed);
        }
    }
    return {};
}
} // namespace

int main(int argc, char* argv[])
{
    QGuiApplication app(argc, argv);
#if defined(Q_OS_WIN) && defined(GCS_LIVE_VIEW)
    const QDir runtime(app.applicationDirPath());
    if (runtime.exists("gstreamer-1.0")) {
        qputenv("GST_PLUGIN_SYSTEM_PATH_1_0", runtime.filePath("gstreamer-1.0").toUtf8());
        qputenv("GST_PLUGIN_SCANNER_1_0", runtime.filePath("gst-plugin-scanner.exe").toUtf8());
    }
#endif
    app.setQuitOnLastWindowClosed(false);
    QCoreApplication::setOrganizationName(QStringLiteral("ARKABOTICS"));
    QCoreApplication::setApplicationName(QStringLiteral("ARKABOTICS GCS-01"));
    QCoreApplication::setApplicationVersion(QStringLiteral(GCS_VERSION));

    QCommandLineParser parser;
    parser.addHelpOption();
    parser.addVersionOption();
    parser.addOptions(
        {{"map-backend-info", "Inspect optional native map module availability and exit."},
         {"smoke-test", "Close after the first frame and any requested initial observation."},
         {"desktop", "Resizable development window with a local simulation by default."},
         {"preview", "Fixed logical controller preview (implies desktop).", "WIDTHxHEIGHT"},
         {"fullscreen", "Start in fullscreen mode on the selected Qt display."},
         {"profile",
          "Override saved profile: auto, efficiency, balanced, high-performance or custom.",
          "name"},
         {"scenario", "Run normal, delayed, missing, invalid, interrupted or subsystem-failure.",
          "name"},
         {"seed", "Unsigned simulation seed.", "number", "1"},
         {"recording", "Play a trusted local CSV v1 recording.", "file"}});
#ifdef GCS_LIVE_VIEW
    gcs::addVideoOptions(parser);
    parser.addOption({"media-smoke-test", "Require a Live View texture before closing."});
#endif
    parser.addOption(
        {"live-position", "Read LIVE SBC v1 on loopback UDP for one aircraft.", "vehicle:port"});
    parser.process(app);
    if (parser.isSet("map-backend-info"))
        return gcs::reportMapBackend();
    const auto desktop = gcs::Desktop::parse(parser);
    if (!desktop) {
        qCritical("Choose one preview size (800x480, 1024x600, 1280x720 or 1920x1080) without "
                  "fullscreen");
        return EXIT_FAILURE;
    }
    const auto profile = gcs::parseProfile(parser.value("profile"));
    if (parser.isSet("profile") && (!profile || parser.values("profile").size() > 1)) {
        qCritical("Select one profile: auto, efficiency, balanced, high-performance or custom");
        return EXIT_FAILURE;
    }
#ifdef GCS_LIVE_VIEW
    const bool mediaSmoke = parser.isSet("media-smoke-test");
#else
    constexpr bool mediaSmoke = false;
#endif
    const bool smoke = parser.isSet("smoke-test") || mediaSmoke;
    const bool fullscreen = parser.isSet("fullscreen");
    std::unique_ptr<gcs::PositionBridge> bridge;
    if (parser.isSet("live-position")) {
        const auto parts = parser.value("live-position").split(':');
        const auto id = parts.value(0).toLongLong();
        const auto port = parts.value(1).toUShort();
        if (id <= 0 || !port || parts.size() != 2 || parser.values("live-position").size() != 1 ||
            parser.isSet("scenario") || parser.isSet("seed") || parser.isSet("recording")) {
            qCritical("Use --live-position vehicle:port without simulation or recording options");
            return EXIT_FAILURE;
        }
        bridge = std::make_unique<gcs::PositionBridge>(static_cast<gcs::flight::AircraftId>(id));
        if (!bridge->listen(port)) {
            qCritical("Cannot bind live telemetry on localhost");
            return EXIT_FAILURE;
        }
    }
    const bool requested = (desktop->enabled && !bridge) || parser.isSet("scenario") ||
                           parser.isSet("recording") || parser.isSet("seed");
    auto source = requested ? selectedSource(parser, desktop->enabled) : nullptr;
    if (!parser.positionalArguments().isEmpty() || (requested && !source)) {
        qCritical("Select one recording or one scenario with an optional unsigned seed");
        return EXIT_FAILURE;
    }

    bool frameSeen = false;
    bool smokeReady = false;
    bool closing = false;
    int outcome = EXIT_SUCCESS;
    gcs::SessionRunner runner([] { return std::make_unique<gcs::Simulation>(); });
    const auto path = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    gcs::SettingsController settings(
        std::make_shared<gcs::JsonSettings>(
            path.isEmpty() ? QString{} : path + QStringLiteral("/performance.json")),
        gcs::probeHardware);
    gcs::LiveModel* liveModel = nullptr;
#ifdef GCS_LIVE_VIEW
    const auto video = gcs::videoOptions(parser);
    if (!video) {
        qCritical("Choose one supported video input and a valid recording directory");
        return EXIT_FAILURE;
    }
    gcs::LiveController live(*video);
    liveModel = &live.model();
#endif
    gcs::EventJournal journal(smoke ? gcs::EventStore{}
                                    : gcs::localEvents(QStandardPaths::writableLocation(
                                          QStandardPaths::AppLocalDataLocation)));
    gcs::MapBackend mapBackend;
    QQmlApplicationEngine engine;
    const auto finishClose = [&] {
        if (!closing || settings.saving() || runner.snapshot().status.phase != gcs::Phase::Idle)
            return;
#ifdef GCS_LIVE_VIEW
        if (live.pending())
            return;
        if (mediaSmoke && outcome == EXIT_SUCCESS &&
            (live.state().cleanupFailed || live.state().overdue || live.model().sourceFault())) {
            qCritical("Media smoke failed during presentation or shutdown");
            outcome = EXIT_FAILURE;
        }
#endif
        journal.shutdown();
        if (!journal.pending())
            app.exit(outcome);
    };
    QObject::connect(&journal, &gcs::EventJournal::settled, &app, finishClose);
    QObject::connect(&settings, &gcs::SettingsController::settled, &app, finishClose);
#ifdef GCS_LIVE_VIEW
    QObject::connect(&live, &gcs::LiveController::settled, &app, finishClose);
#endif
    QObject::connect(&settings, &gcs::SettingsController::ready, &engine, [&] {
        if (settings.effective().backend == gcs::Backend::Software) {
            QQuickWindow::setSceneGraphBackend(QStringLiteral("software"));
        }
        auto& telemetry = bridge ? bridge->model() : runner.model();
        journal.observe(telemetry, settings.model(), liveModel);
        auto* window = gcs::loadMainWindow(engine, app.applicationName(), &telemetry,
                                           gcs::PerformanceProfile::Balanced, &settings.model(),
                                           liveModel, &journal.model());
        if (!window) {
            app.exit(EXIT_FAILURE);
            return;
        }
        window->setProperty("mapBackend", QVariant::fromValue(&mapBackend));
        desktop->configure(*window);
        settings.observeWindow(*window);
#ifdef GCS_LIVE_VIEW
        live.configure(settings.effective().sampling);
        QObject::connect(&settings, &gcs::SettingsController::configurationChanged, &live,
                         [&] { live.configure(settings.effective().sampling); });
        if (!live.attach(*window)) {
            qCritical("Live View endpoint is missing");
            app.exit(EXIT_FAILURE);
            return;
        }
#endif
        const auto finishSmoke = [&, window] {
            if (smoke && frameSeen && (!requested || runner.snapshot().sample) && !closing) {
#ifdef GCS_LIVE_VIEW
                if (mediaSmoke) {
                    if (live.model().sourceFault()) {
                        qCritical().noquote()
                            << "Media smoke failed:" << live.model().sourceMessage();
                        outcome = EXIT_FAILURE;
                        window->close();
                        return;
                    }
                    if (!live.hasVideoTexture())
                        return;
                }
#endif
                smokeReady =
                    (!fullscreen || window->visibility() == QWindow::FullScreen) &&
                    (!desktop->preview.isValid() || (window->size() == desktop->preview &&
                                                     window->minimumSize() == desktop->preview &&
                                                     window->maximumSize() == desktop->preview));
                if (!smokeReady)
                    qCritical("Window geometry differs from the requested mode");
                window->close();
            }
        };
        QObject::connect(&app, &QGuiApplication::lastWindowClosed, &runner, [&] {
            closing = true;
            settings.shutdown();
            runner.stop();
#ifdef GCS_LIVE_VIEW
            live.shutdown();
#endif
            finishClose();
        });
        QObject::connect(
            &runner.model(), &gcs::SessionModel::phaseChanged, window,
            [&, window, finishSmoke] {
                const auto& state = runner.snapshot();
                if (closing && state.status.phase == gcs::Phase::Idle && !settings.saving()) {
                    finishClose();
                } else if (state.fault && !closing) {
                    auto reason = runner.model().errorText();
                    if (state.fault->line != 0) {
                        reason += QStringLiteral(" line %1").arg(state.fault->line);
                    }
                    qCritical().noquote() << "Source failed:" << reason;
                    // A smoke run must terminate on error. An operator needs time to
                    // inspect the failure and can clear it without restarting.
                    if (smoke) {
                        outcome = EXIT_FAILURE;
                        window->close();
                    }
                } else {
                    finishSmoke();
                }
            },
            Qt::QueuedConnection);

        if (smoke) {
            // A swap can be reported by the render thread. Close on the GUI thread.
            QObject::connect(
                window, &QQuickWindow::frameSwapped, window,
                [&, finishSmoke] {
                    frameSeen = true;
                    finishSmoke();
                },
                Qt::QueuedConnection);
            QTimer::singleShot(std::chrono::seconds{15}, window, [&] {
                qCritical("Timed out waiting for shell or source shutdown");
                runner.stop();
                app.exit(EXIT_FAILURE);
            });
        }

        if (requested && runner.open(std::move(source), true) != gcs::Error::None) {
            qCritical("Could not start source");
            app.exit(EXIT_FAILURE);
            return;
        }
        if (fullscreen) {
            window->showFullScreen();
        } else if (smoke || desktop->enabled) {
            window->show();
        } else {
            window->showMaximized();
        }
    });
    settings.start(profile);
    const int result = app.exec();
    if (smoke && (!smokeReady || !closing)) {
        return EXIT_FAILURE;
    }
    return result;
}
