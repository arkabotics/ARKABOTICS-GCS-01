#include <gcs/Bootstrap.h>
#include <gcs/EventJournal.h>
#include <gcs/LiveController.h>
#include <gcs/SessionRunner.h>
#include <gcs/infrastructure/EventStore.h>
#include <gcs/presentation/SettingsModel.h>
#include <gcs/services/Simulation.h>

#include <QtCore/QDir>
#include <QtCore/QJsonDocument>
#include <QtCore/QTemporaryDir>
#include <QtGui/QGuiApplication>
#include <QtQml/QQmlApplicationEngine>
#ifdef QT_QML_DEBUG
#include <QtQml/QQmlDebuggingEnabler>
#endif
#include <QtQuick/QQuickWindow>
#include <QtTest/QSignalSpy>
#include <QtTest/QTest>

#include <cstdio>
#include <ctime>
#include <stdexcept>

namespace
{
using namespace gcs;
using video::Clock;

void require(bool ok, const char* message)
{
    if (!ok)
        throw std::runtime_error(message);
}

// Service ordinary Qt events between inputs without a polling or animation loop.
void dwell(int ms)
{
    if (ms <= 0)
        return;
    QEventLoop loop;
    QTimer::singleShot(ms, Qt::PreciseTimer, &loop, &QEventLoop::quit);
    loop.exec();
}

QQuickItem* visibleItem(QQuickItem* item, const QString& name)
{
    if (!item->isVisible())
        return nullptr;
    if (item->objectName() == name)
        return item;
    for (auto* child : item->childItems())
        if (auto* found = visibleItem(child, name))
            return found;
    return nullptr;
}

class WindowRun final
{
public:
    WindowRun(const QString& path, const QString& data, bool supporting)
        : live_({video::TestPattern{}, path, false, data})
    {
        SettingsView state;
        state.effective.sampling = Sampling::OneSecond;
        settings_.publish(state);
        settings_.publishHardware({});
        live_.configure(state.effective.sampling);
        if (supporting) {
            runner_ = std::make_unique<SessionRunner>();
            journal_ = std::make_unique<EventJournal>(localEvents(data));
            journal_->observe(runner_->model(), settings_, &live_.model());
        }
        window_ = loadMainWindow(engine_, "GCS benchmark", runner_ ? &runner_->model() : nullptr,
                                 PerformanceProfile::Balanced, &settings_, &live_.model(),
                                 journal_ ? &journal_->model() : nullptr);
    }

    void run(const QString& mode, int seconds, QJsonObject& result)
    {
        require(window_ && live_.attach(*window_), "window creation failed");
        const bool fullscreen = qEnvironmentVariableIntValue("GCS_BENCH_FULLSCREEN") == 1;
        if (fullscreen)
            window_->showFullScreen();
        else
            window_->show();
        auto& model = live_.model();
        auto* surface = window_->findChild<video::Surface*>("liveSurface");
        require(surface && QTest::qWaitForWindowExposed(window_) && QTest::qWaitFor([&] {
                    return surface->textureCount() >= 30 && !model.space().isEmpty();
                }),
                "source or storage not ready");
        const auto api = window_->rendererInterface()->graphicsApi();
        result["platform"] = QGuiApplication::platformName();
        result["fullscreen"] = window_->visibility() == QWindow::FullScreen;
        if (fullscreen)
            require(result["fullscreen"].toBool(), "fullscreen request failed");
        else
            require(api == QSGRendererInterface::Software,
                    "expected the software benchmark backend");
        switch (api) {
        case QSGRendererInterface::Software:
            result["renderer"] = "Software";
            break;
        case QSGRendererInterface::OpenGL:
            result["renderer"] = "OpenGL";
            break;
        case QSGRendererInterface::Vulkan:
            result["renderer"] = "Vulkan";
            break;
        default:
            throw std::runtime_error("unrecognized Linux scene graph API");
        }
        result["windowWidth"] = window_->width();
        result["windowHeight"] = window_->height();
        auto* monitor = model.diagnostics();
        const bool capture = mode == "navigation" || mode == "capture" || runner_;
        if (runner_) {
            require(runner_->open(std::make_unique<Simulation>()) == Error::None &&
                        QTest::qWaitFor(
                            [&] { return runner_->snapshot().status.phase == Phase::Paused; }),
                    "simulation failed");
            require(runner_->seek(Milliseconds{90000}) == Error::None && QTest::qWaitFor([&] {
                        return runner_->snapshot().status.phase == Phase::Paused;
                    }) &&
                        runner_->play() == Error::None,
                    "cannot prepare trail");
        }
        if (mode == "on")
            monitor->toggleRequested();
        else if (mode == "engineering") {
            click("liveMenu");
            click("openEngineering");
        }
        require(monitor->active() == (mode == "on" || mode == "engineering"), "observer mismatch");
        if (capture) {
            click("liveRecord");
            const auto request = Clock::now();
            click("confirmRecord");
            require(QTest::qWaitFor([&] { return model.recording() || model.recordFailed(); }) &&
                        model.recording(),
                    "recording admission failed");
            result["startToActiveMs"] = diag::milliseconds(Clock::now() - request);
        }

        const auto id = live_.state().id;
        const auto first = live_.state().delivered;
        const auto replacements = live_.state().replaced;
        const auto textures = surface->textureCount();
        const auto start = Clock::now();
        const auto cpu = std::clock();
        if (runner_)
            tour(start, result);
        else if (mode == "library")
            pages(result);
        else if (mode == "engineering")
            dwell(seconds * 1000);
        else
            inputs(mode, seconds, start, result);

        result["cpuSecondsActive"] = static_cast<double>(std::clock() - cpu) / CLOCKS_PER_SEC;
        result["activeMs"] = diag::milliseconds(Clock::now() - start);
        result["delivered"] = qint64(live_.state().delivered - first);
        result["inboxReplaced"] = qint64(live_.state().replaced - replacements);
        result["textures"] = qint64(surface->textureCount() - textures);
        result["diagnosticPoints"] = monitor->reading()["count"].toInt();
        require(model.running() && id == live_.state().id, "source interrupted or replaced");
        if (capture) {
            require(model.recording(), "recording interrupted");
            const auto stop = Clock::now();
            click("liveRecord");
            require(QTest::qWaitFor(
                        [&] {
                            return !model.busy() &&
                                   (model.recordFailed() || model.library()->publications() == 1);
                        },
                        30000) &&
                        !model.recordFailed(),
                    "publication failed");
            result["stopToLibraryMs"] = diag::milliseconds(Clock::now() - stop);
            result["publications"] = model.library()->publications();
            const auto& saved = live_.recordingState();
            result["acceptedFrames"] = qint64(saved.artifact.frames);
            result["startMs"] = saved.timings.start.count();
            result["maxQueueAgeMs"] = saved.timings.maxQueueAge.count();
            result["maxPushMs"] = saved.timings.maxPush.count();
            result["drainMs"] = saved.timings.drain.count();
            result["sealMs"] = saved.timings.seal.count();
            result["verifyMs"] = saved.timings.verify.count();
            result["publishMs"] = saved.timings.publish.count();
            result["stopToPublicationMs"] = saved.timings.stopToPublication.count();
            result["stopToTerminalMs"] = saved.timings.stopToTerminal.count();
            result["recordingOverdue"] = saved.overdue;
            require(saved.phase == video::CapturePhase::Saved && !saved.cleanupFailed &&
                        !saved.artifact.limitReached,
                    "recording incomplete");
        }
        if (monitor->active()) {
            require(result["diagnosticPoints"].toInt() >= 2, "diagnostics did not sample");
            monitor->toggleRequested();
        }
    }

    bool settle(QJsonObject& result)
    {
        result["recordingNotice"] = live_.model().recordNotice();
        live_.shutdown();
        if (runner_) {
            runner_->stop();
            journal_->shutdown();
        }
        return QTest::qWaitFor(
            [&] { return !live_.pending() && (!journal_ || !journal_->pending()); }, 15000);
    }

private:
    void click(const QString& name) const
    {
        auto* item = visibleItem(window_->contentItem(), name);
        require(item && item->isEnabled(), "missing or disabled control");
        const auto point = item->mapToScene(item->boundingRect().center()).toPoint();
        require(window_->contentItem()->boundingRect().contains(point), "control outside window");
        QTest::mouseClick(window_, Qt::LeftButton, Qt::NoModifier, point);
    }

    void tour(diag::Time start, QJsonObject& result)
    {
        QJsonArray times;
        for (int i = 0; i < 12; ++i) {
            const int index = (i + 1) % 6;
            if (index == 1) {
                QSignalSpy menuSwap(window_, &QQuickWindow::frameSwapped);
                click("liveMenu");
                require(menuSwap.wait(1500) && visibleItem(window_->contentItem(), "nav1"),
                        "menu unavailable");
            }
            QSignalSpy swap(window_, &QQuickWindow::frameSwapped);
            const auto before = Clock::now();
            click("nav" + QString::number(index));
            require(!swap.isEmpty() || swap.wait(1500), "workspace did not render");
            times.append(diag::milliseconds(Clock::now() - before));
            result["completedSteps"] = i + 1;
            result["lastPage"] = window_->property("workspace").toInt();
            require(result["lastPage"].toInt() == index, "wrong workspace after navigation");
            require(live_.model().recording(), "navigation interrupted recording");
            require(!index || visibleItem(window_->contentItem(), "workspaceStop"),
                    "Stop unavailable on workspace");
            dwell((i + 1) * 500 - qRound(diag::milliseconds(Clock::now() - start)));
        }
        result["clickToSwapMs"] = times;
        result["eventStorage"] = journal_->model().status();
    }

    void inputs(const QString& mode, int seconds, diag::Time start, QJsonObject& result)
    {
        const bool navigate = mode == "navigation";
        const int step = navigate ? 500 : 250;
        auto* view = visibleItem(window_->contentItem(), "liveView");
        require(view, "no live view");
        QJsonArray latencies;
        for (int i = 0; i < seconds * 1000 / step; ++i) {
            const bool away = i % 2 == 0;
            const bool guides = view->property("guides").toBool();
            QSignalSpy swap(window_, &QQuickWindow::frameSwapped);
            const auto before = Clock::now();
            click(navigate ? (away ? "liveSettings" : "nav0") : "gridToggle");
            require(!swap.isEmpty() || swap.wait(1500), "missing UI swap");
            latencies.append(diag::milliseconds(Clock::now() - before));
            if (navigate) {
                require(view->isVisible() != away && live_.model().recording(),
                        "navigation failed");
                if (away)
                    require(visibleItem(window_->contentItem(), "workspaceStop"), "lost Stop");
            } else
                require(view->property("guides").toBool() != guides, "grid unchanged");
            dwell((i + 1) * step - qRound(diag::milliseconds(Clock::now() - start)));
        }
        result["clickToSwapMs"] = latencies;
    }

    void pages(QJsonObject& result)
    {
        auto* library = live_.model().library();
        QJsonArray times;
        for (int i = 0; i < 10; ++i) {
            QSignalSpy progress(library, &LibraryModel::progressChanged);
            const auto start = Clock::now();
            click(i == 0 ? "openLibrary" : i % 2 ? "nextPage" : "previousPage");
            require(!progress.isEmpty(), "no page request");
            if (library->busy())
                require(progress.wait(8000), "page timeout");
            require(!library->busy() && !library->failed() && library->page() == i % 2 &&
                        library->total() == 12 && library->items().size() == 6,
                    "incorrect page");
            for (const auto& value : library->items())
                require(!value.toMap()["poster"].toString().isEmpty(), "missing thumbnail");
            const auto ready = Clock::now();
            QSignalSpy swap(window_, &QQuickWindow::frameSwapped);
            require(swap.wait(1500), "no page swap");
            times.append(QJsonObject{{"modelMs", diag::milliseconds(ready - start)},
                                     {"swapMs", diag::milliseconds(Clock::now() - start)}});
            dwell(100);
        }
        click("closeLibrary");
        result["pages"] = times;
    }

    std::unique_ptr<SessionRunner> runner_;
    std::unique_ptr<EventJournal> journal_;
    SettingsModel settings_;
    LiveController live_;
    QQmlApplicationEngine engine_;
    QQuickWindow* window_{};
};
} // namespace

int main(int argc, char** argv)
{
    QGuiApplication app(argc, argv);
    app.setQuitOnLastWindowClosed(false);
    const auto mode = qEnvironmentVariable("GCS_BENCH_CASE");
    const auto seconds = qEnvironmentVariableIntValue("GCS_BENCH_SECONDS");
    const auto path = qEnvironmentVariable("GCS_BENCH_DIR");
    QTemporaryDir data;
    if (!QStringList{"off", "on", "capture", "navigation", "library", "engineering", "workspaces"}
             .contains(mode) ||
        seconds < 3 || seconds > (mode == "capture" ? 120 : 30) || !data.isValid() ||
        !QDir::isAbsolutePath(path) || !QDir(path).exists())
        return 2;
    QJsonObject result{{"case", mode}};
    WindowRun run(path, data.path(), mode == "workspaces");
    try {
        run.run(mode, seconds, result);
    } catch (const std::exception& e) {
        result["error"] = QString::fromUtf8(e.what());
    }
    if (!run.settle(result))
        result["error"] = "shutdown timeout";
    std::puts(QJsonDocument(result).toJson(QJsonDocument::Compact).constData());
    return result.contains("error") ? 1 : 0;
}
