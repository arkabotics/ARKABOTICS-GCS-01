#include <gcs/Bootstrap.h>
#include <gcs/SessionRunner.h>
#include <gcs/infrastructure/LocalRecording.h>
#include <gcs/services/Recording.h>
#include <gcs/services/Simulation.h>

#include <QtCore/QCommandLineParser>
#include <QtCore/QTimer>
#include <QtGui/QGuiApplication>
#include <QtQml/QQmlApplicationEngine>
#include <QtQuick/QQuickWindow>

#include <chrono>
#include <cstdlib>

namespace
{
std::unique_ptr<gcs::Source> selectedSource(const QCommandLineParser& parser)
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
    const auto name = parser.value("scenario");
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
    app.setQuitOnLastWindowClosed(false);
    QCoreApplication::setOrganizationName(QStringLiteral("ARKABOTICS"));
    QCoreApplication::setApplicationName(QStringLiteral("ARKABOTICS GCS-01"));

    QCommandLineParser parser;
    parser.addHelpOption();
    parser.addOptions(
        {{"smoke-test", "Close after the first frame and any requested initial observation."},
         {"scenario", "Run normal, delayed, missing, invalid, interrupted or subsystem-failure.",
          "name"},
         {"seed", "Unsigned simulation seed.", "number", "1"},
         {"recording", "Play a trusted local CSV v1 recording.", "file"}});
    parser.process(app);
    const bool smoke = parser.isSet("smoke-test");
    const bool requested =
        parser.isSet("scenario") || parser.isSet("recording") || parser.isSet("seed");
    auto source = selectedSource(parser);
    if (!parser.positionalArguments().isEmpty() || (requested && !source)) {
        qCritical("Select one recording or one scenario with an optional unsigned seed");
        return EXIT_FAILURE;
    }

    bool frameSeen = false;
    bool smokeReady = false;
    bool closing = false;
    int outcome = EXIT_SUCCESS;
    gcs::SessionRunner runner([] { return std::make_unique<gcs::Simulation>(); });
    QQmlApplicationEngine engine;
    auto* window = gcs::loadMainWindow(engine, app.applicationName(), &runner.model());
    if (!window) {
        return EXIT_FAILURE;
    }

    const auto finishSmoke = [&] {
        if (smoke && frameSeen && (!requested || runner.snapshot().sample) && !closing) {
            smokeReady = true;
            window->close();
        }
    };
    QObject::connect(&app, &QGuiApplication::lastWindowClosed, &runner, [&] {
        closing = true;
        runner.stop();
        if (runner.snapshot().status.phase == gcs::Phase::Idle) {
            app.exit(outcome);
        }
    });
    QObject::connect(
        &runner.model(), &gcs::SessionModel::phaseChanged, window,
        [&] {
            const auto& state = runner.snapshot();
            if (closing && state.status.phase == gcs::Phase::Idle) {
                app.exit(outcome);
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
            [&] {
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
        return EXIT_FAILURE;
    }
    if (smoke) {
        window->show();
    } else {
        window->showMaximized();
    }
    const int result = app.exec();
    if (smoke && (!smokeReady || !closing)) {
        return EXIT_FAILURE;
    }
    return result;
}
