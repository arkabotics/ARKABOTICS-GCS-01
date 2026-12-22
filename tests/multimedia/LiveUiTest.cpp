#include <gcs/Bootstrap.h>
#include <gcs/LiveController.h>
#include <gcs/presentation/SettingsModel.h>

#include <QtCore/QDir>
#include <QtCore/QJsonDocument>
#include <QtCore/QPointer>
#include <QtCore/QTemporaryDir>
#include <QtQml/QQmlApplicationEngine>
#include <QtQuick/QQuickWindow>
#include <QtTest/QSignalSpy>
#include <QtTest/QTest>

#include <algorithm>
#include <array>
#include <ctime>
#include <memory>

using namespace gcs;

namespace
{
// Follow the visual hierarchy so modal popups and delegates are hit-tested too.
QQuickItem* visibleItem(QQuickItem* parent, const QString& name)
{
    if (!parent || !parent->isVisible())
        return nullptr;
    if (parent->objectName() == name)
        return parent;
    for (auto* child : parent->childItems())
        if (auto* item = visibleItem(child, name))
            return item;
    return nullptr;
}

class Screen final
{
public:
    explicit Screen(LiveOptions options)
        : owner([&] {
              if (options.catalogData.isEmpty())
                  options.catalogData = metadata.path();
              return options;
          }())
    {
        SettingsView state;
        state.effective.animations = false;
        settings.publish(state);
        settings.publishHardware({});
        window = loadMainWindow(engine, "Live UI test", nullptr, PerformanceProfile::Balanced,
                                &settings, &owner.model());
    }

    ~Screen()
    {
        owner.shutdown();
        if (!QTest::qWaitFor([this] { return !owner.pending(); }, 8000))
            QTest::qFail("Session did not settle", __FILE__, __LINE__);
        for (const auto& [path, image] : pendingShots)
            if (!image.save(path))
                QTest::qFail("Cannot save recording screenshot", __FILE__, __LINE__);
    }

    bool show()
    {
        if (!window || !owner.attach(*window))
            return false;
        window->show();
        return QTest::qWaitForWindowExposed(window);
    }

    QQuickItem* item(const QString& name) const
    {
        return visibleItem(window->contentItem(), name);
    }

    void click(const QString& name, bool touch = false) const
    {
        QVERIFY2(QTest::qWaitFor([&] { return item(name) && item(name)->isEnabled(); }),
                 qPrintable(name));
        auto* target = item(name);
        const auto point = target->mapToScene(target->boundingRect().center()).toPoint();
        QVERIFY2(window->contentItem()->boundingRect().contains(point), qPrintable(name));
        if (touch) {
            QTest::touchEvent(window, device.get()).press(0, point, window);
            QTest::touchEvent(window, device.get()).release(0, point, window);
        } else
            QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, point);
    }

    void rendered() const
    {
        QSignalSpy frame(window, &QQuickWindow::frameSwapped);
        window->update();
        QVERIFY(frame.wait(1500));
    }

    void capture(const QString& name)
    {
        const auto output = qEnvironmentVariable("GCS_LIVE_CAPTURE");
        if (output.isEmpty())
            return;
        rendered();
        const auto image = window->grabWindow();
        QVERIFY(!image.isNull());
        const auto path = QDir(output).filePath(name + ".png");
        // Optional PNG compression on the GUI thread can stall a live capture.
        // Keep only the requested in-recording views until the session drains.
        if (owner.model().busy()) {
            QVERIFY(pendingShots.size() < 3);
            pendingShots.emplaceBack(path, image);
        } else {
            QVERIFY(image.save(path));
        }
    }

    QList<std::pair<QString, QImage>> pendingShots;
    QTemporaryDir metadata;
    SettingsModel settings;
    LiveController owner;
    std::unique_ptr<QPointingDevice> device{QTest::createTouchDevice()};
    QQmlApplicationEngine engine;
    QQuickWindow* window{};
};

void measure(Screen& screen)
{
    auto* view = screen.item("liveView");
    QVERIFY(view);
    const bool recording = screen.owner.model().recording();
    QElapsedTimer timer;
    timer.start();
    const auto before = screen.owner.state().delivered;
    std::array<qint64, 20> times{};
    for (auto& latency : times) {
        const auto grid = view->property("guides").toBool();
        QSignalSpy swap(screen.window, &QQuickWindow::frameSwapped);
        const auto start = timer.nsecsElapsed();
        screen.click("gridToggle");
        QVERIFY(view->property("guides").toBool() != grid);
        QVERIFY(!swap.isEmpty() || swap.wait(500));
        latency = (timer.nsecsElapsed() - start) / 1000;
        QTest::qWait(80);
    }
    std::sort(times.begin(), times.end());
    const auto delivered = screen.owner.state().delivered - before;
    qInfo("Live UI recording=%d samples=20 p95_us=%lld max_us=%lld elapsed_ms=%lld delivered=%llu",
          int(recording), static_cast<long long>(times[18]), static_cast<long long>(times.back()),
          static_cast<long long>(timer.elapsed()), static_cast<unsigned long long>(delivered));
    QVERIFY(delivered > 10);
    QVERIFY(times.back() < 500000);
    if (recording) {
        const auto& state = screen.owner.recordingState();
        qInfo("Capture phase=%s error=%s pressure=%s frames=%llu peak_bytes=%llu "
              "max_queue_ms=%.2f max_push_ms=%.2f",
              video::name(state.phase), video::name(state.error), video::name(state.pressure),
              static_cast<unsigned long long>(state.artifact.frames),
              static_cast<unsigned long long>(state.peakQueueBytes),
              state.timings.maxQueueAge.count(), state.timings.maxPush.count());
    }
    QCOMPARE(recording, screen.owner.model().recording());
}
} // namespace

class LiveUiTest final : public QObject
{
    Q_OBJECT
private slots:
    void init()
    {
        QTest::failOnWarning(QRegularExpression(".*"));
    }

    void networkControls()
    {
        QTemporaryDir dir;
        Screen screen({video::TestPattern{}, dir.path()});
        QVERIFY(screen.show());
        auto& live = screen.owner.model();
        QVERIFY(QTest::qWaitFor([&] { return live.running(); }));
        screen.click("liveMenu");
        screen.click("openStream", true);
        screen.rendered();
        auto* field = screen.item("streamEndpoint");
        auto* connectButton = screen.item("connectStream");
        QVERIFY(field && connectButton);
        field->setProperty("text", "rtsp://name:secret@host");
        QVERIFY(!connectButton->isEnabled());
        field->setProperty("text", "rtsp://127.0.0.1:1/camera");
        QVERIFY(connectButton->isEnabled());
        screen.click("streamRetries", true);
        screen.click("streamLatency");
        screen.click("connectStream");
        QVERIFY(QTest::qWaitFor([&] { return live.network() && live.sourceFault(); }));
        QVERIFY(!live.running());
        QVERIFY(!live.sourceMessage().contains("127.0.0.1"));
        screen.click("liveMenu");
        screen.click("openStream");
        screen.rendered();
        QVERIFY(screen.item("streamEndpoint"));
        QVERIFY(screen.item("streamEndpoint")->property("text").toString().isEmpty());
        screen.click("disconnectStream", true);
        QVERIFY(QTest::qWaitFor([&] { return screen.owner.state().phase == video::Phase::Idle; }));
        QVERIFY(!live.running());
        screen.click("useTestVideo");
        QVERIFY(QTest::qWaitFor([&] { return live.running() && !live.network(); }));
    }

    void engineeringWorkspace()
    {
        QTemporaryDir dir;
        Screen screen({video::TestPattern{}, dir.path()});
        screen.owner.configure(Sampling::Manual);
        QVERIFY(screen.show());
        auto& live = screen.owner.model();
        auto* monitor = live.diagnostics();
        QVERIFY(!monitor->active());
        QCOMPARE(monitor->interval(), 0);
        QVERIFY(QTest::qWaitFor([&] { return live.running() && !live.space().isEmpty(); }));
        const auto sample = [&] {
            screen.click("sampleDiagnostics");
            QVERIFY(QTest::qWaitFor([&] { return !monitor->collecting(); }));
        };
        screen.click("liveMenu");
        screen.click("openEngineering", true);
        QVERIFY(screen.item("engineeringPage"));
        QVERIFY(monitor->active());
        QVERIFY(QTest::qWaitFor([&] { return !monitor->collecting(); }));
        QCOMPARE(monitor->reading()["count"].toInt(), 1);
        const QPointer<QQuickItem> timing = screen.item("diagnosticTiming0");
        const QPointer<QQuickItem> field = screen.item("diagnosticField1");
        QVERIFY(timing && field);
        const auto cell = [&](const QString& name) {
            auto* item = screen.item(name);
            return item ? item->property("text").toString() : QString{};
        };
        QCOMPARE(cell("diagnosticFieldValue1"), QString("—"));
        screen.click("engineeringRecord");
        screen.click("confirmRecord");
        QVERIFY(QTest::qWaitFor([&] { return live.recording(); }));
        screen.rendered();
        QTest::qWait(350);
        sample();
        QCOMPARE(monitor->reading()["count"].toInt(), 2);
        QVERIFY(timing && field);
        QCOMPARE(screen.item("diagnosticTiming0"), timing.data());
        QCOMPARE(screen.item("diagnosticField1"), field.data());
        QVERIFY(cell("diagnosticFieldValue1").endsWith(" fps"));
        screen.click("diagnosticTab1");
        QCOMPARE(cell("diagnosticFieldName0"), QString("Engine"));
        QVERIFY(!screen.item("diagnosticTiming0"));
        screen.capture("system");
        screen.click("exitEngineering");
        QVERIFY(!screen.item("engineeringPage"));
        QVERIFY(monitor->active());
        screen.click("liveMenu");
        screen.click("openEngineering");
        screen.click("engineeringRecord");
        QVERIFY(QTest::qWaitFor([&] { return !live.busy(); }, 8000));
        QVERIFY(!live.recordFailed());
        sample();
        screen.click("diagnosticTab2");
        screen.capture("events");
        screen.click("diagnosticTab0");
        QCOMPARE(cell("diagnosticFieldName0"), QString("Source • nominal"));
        QVERIFY(screen.item("diagnosticTiming0"));
        screen.window->resize(960, 540);
        screen.rendered();
        screen.capture("compact");
        screen.click("toggleDiagnostics");
        QVERIFY(!monitor->active());
        const auto frozen = monitor->reading();
        monitor->sampleRequested();
        QTest::qWait(100);
        QCOMPARE(monitor->reading(), frozen);
        screen.click("exportDiagnostics", true);
        QVERIFY(QTest::qWaitFor([&] { return !monitor->exporting(); }));
        QVERIFY2(monitor->error().isEmpty(), qPrintable(monitor->error()));
        QFile file(monitor->path());
        QVERIFY(file.open(QIODevice::ReadOnly));
        const auto json = file.readAll();
        QVERIFY(!json.contains(dir.path().toUtf8()));
        const auto report = QJsonDocument::fromJson(json).object();
        QCOMPARE(report["schema"].toString(), QString("arkabotics.engineering/1"));
        const auto points = report["samples"].toArray();
        QCOMPARE(points.size(), 3);
        const auto point = points.at(1).toObject();
        QCOMPARE(point["recorder"].toString(), QString("active"));
        QCOMPARE(point["format"].toObject()["width"].toInt(), 1280);
        QVERIFY(point["recordDurationMs"].toDouble() > 0);
        QVERIFY(point["format"].toObject()["hardwareDecodeUsed"].isBool());
        QVERIFY(!point["format"].toObject()["hardwareDecodeUsed"].toBool());
        QVERIFY(point["presentedFpsEstimate"].toDouble() > 0);
        QVERIFY(point["cpuCorePercent"].isDouble());
        QVERIFY(point["rssKiB"].toDouble() > 0);
        QVERIFY(point["sinkToSubmitMs"].toObject()["n"].toInt() > 0);
        QVERIFY(point["pressToSwapMs"].toObject()["n"].toInt() > 0);
        QVERIFY(point["swapIntervalMs"].toObject()["n"].toInt() > 0);
        QVERIFY(points.last().toObject()["publishedBytes"].toDouble() > 0);
        QVERIFY(report["events"].toArray().size() >= 5);
        QVERIFY(report["environment"].toObject()["backend"].toString().contains("GStreamer"));
        screen.owner.configure(Sampling::FiveSeconds);
        QCOMPARE(monitor->interval(), 5000);
        screen.click("toggleDiagnostics");
        QVERIFY(QTest::qWaitFor([&] { return !monitor->collecting(); }));
        QCOMPARE(monitor->reading()["count"].toInt(), 1);
        QCOMPARE(cell("diagnosticFieldValue1"), QString("—"));
        screen.click("exportDiagnostics");
        screen.owner.shutdown();
        QVERIFY(QTest::qWaitFor([&] { return !screen.owner.pending(); }, 8000));
        QVERIFY(!monitor->active());
        QVERIFY(QFile::exists(monitor->path()));
    }

    void diagnosticsRecovery()
    {
        QTemporaryDir dir;
        Screen screen({video::Clip{dir.filePath("missing.webm").toStdString()}, dir.path()});
        QVERIFY(screen.show());
        auto& live = screen.owner.model();
        QVERIFY(QTest::qWaitFor([&] { return live.sourceFault(); }));
        auto* monitor = live.diagnostics();
        monitor->toggleRequested();
        QVERIFY(QTest::qWaitFor([&] { return !monitor->collecting(); }));
        QVERIFY(
            monitor->events().last().toMap()["error"].toString().contains("source-unavailable"));
        screen.click("useTestVideo");
        QVERIFY(QTest::qWaitFor([&] { return live.running(); }));
        monitor->sampleRequested();
        QVERIFY(QTest::qWaitFor([&] { return !monitor->collecting(); }));
        QCOMPARE(monitor->reading()["session"].toString(), QString("2"));
        QCOMPARE(monitor->reading()["fps"].toMap()["value"].toString(), QString("—"));
        monitor->sampleRequested();
        monitor->toggleRequested();
        QVERIFY(!monitor->active());
        QVERIFY(QTest::qWaitFor([&] { return !monitor->collecting(); }));
        QCOMPARE(monitor->reading()["count"].toInt(), 2);
    }

    void diagnosticCost()
    {
        QTemporaryDir dir;
        Screen screen({video::TestPattern{}, dir.path()});
        screen.owner.configure(Sampling::OneSecond);
        QVERIFY(screen.show());
        auto* monitor = screen.owner.model().diagnostics();
        QVERIFY(QTest::qWaitFor([&] { return screen.owner.state().delivered >= 10; }));
        const bool extended = qEnvironmentVariableIsSet("GCS_DIAGNOSTIC_BENCH");
        for (const bool enabled : {false, true, true, false}) {
            if (enabled != monitor->active())
                monitor->toggleRequested();
            const auto frames = screen.owner.state().delivered;
            const auto cpu = std::clock();
            QElapsedTimer timer;
            timer.start();
            QTest::qWait(extended ? 6000 : 1250);
            const double seconds = static_cast<double>(timer.nsecsElapsed()) / 1e9;
            const double process = static_cast<double>(std::clock() - cpu) / CLOCKS_PER_SEC;
            const auto delivered = screen.owner.state().delivered - frames;
            qInfo("monitor=%d seconds=%.3f core_pct=%.2f delivered=%llu fps=%.2f", int(enabled),
                  seconds, process * 100 / seconds, static_cast<unsigned long long>(delivered),
                  static_cast<double>(delivered) / seconds);
            QVERIFY(delivered > 5);
            if (enabled)
                QVERIFY(monitor->reading()["count"].toInt() >= 2);
        }
    }

    void engineeringPlayback()
    {
        const auto output = qEnvironmentVariable("GCS_DIAGNOSTIC_REPORT");
        const auto path = qEnvironmentVariable("GCS_LIVE_FIXTURE", "fixture.mp4");
        QTemporaryDir directory;
        Screen screen({video::Clip{path.toStdString()}, directory.path()});
        screen.owner.configure(Sampling::Manual);
        QVERIFY(screen.show());
        auto* monitor = screen.owner.model().diagnostics();
        QVERIFY(QTest::qWaitFor([&] { return screen.owner.model().running(); }));
        screen.click("liveMenu");
        screen.click("openEngineering");
        QVERIFY(QTest::qWaitFor([&] { return !monitor->collecting(); }));
        QVERIFY(screen.owner.state().latest);
        const auto decoder = QString::fromStdString(screen.owner.state().latest->format.decoder);
        if (path == "fixture.mp4")
            QCOMPARE(decoder, QString("openh264dec"));
        QVERIFY(decoder == "openh264dec" || decoder == "vp8dec");
        const auto details = monitor->reading()["details"].toList();
        QVERIFY(std::any_of(details.cbegin(), details.cend(), [&](const QVariant& row) {
            return row.toMap()["value"].toString().contains(decoder);
        }));
        if (!output.isEmpty()) {
            // Extended local run with a long fixture in a private test directory.
            screen.owner.configure(Sampling::OneSecond);
            QTest::qWait(5500);
            screen.click("engineeringRecord");
            screen.click("confirmRecord");
            QVERIFY(QTest::qWaitFor([&] { return screen.owner.model().recording(); }));
            QTest::qWait(14000);
            screen.click("diagnosticTab1");
            screen.capture("playback-system");
            screen.click("diagnosticTab0");
            QTest::qWait(5000);
            screen.capture("performance");
            screen.click("engineeringRecord");
            QVERIFY(QTest::qWaitFor([&] { return !screen.owner.model().busy(); }, 8000));
            QVERIFY(!screen.owner.model().recordFailed());
            QTest::qWait(1700);
            screen.click("diagnosticTab2");
            screen.capture("playback-events");
            screen.click("toggleDiagnostics");
            screen.click("exportDiagnostics");
            QVERIFY(QTest::qWaitFor([&] { return !monitor->exporting(); }));
            QVERIFY(QFile::copy(monitor->path(), output));
        }
    }

    void controlsAndNavigation()
    {
        QTemporaryDir dir;
        Screen screen({video::TestPattern{}, dir.path()});
        QVERIFY(screen.show());
        auto& model = screen.owner.model();
        QVERIFY(QTest::qWaitFor([&] { return model.running() && !model.space().isEmpty(); }));
        auto* surface = screen.window->findChild<video::Surface*>("liveSurface");
        QVERIFY(surface);
        QVERIFY(QTest::qWaitFor([&] { return surface->textureCount() > 3; }));
        QCOMPARE(model.resolution(), QString("1280 × 720"));
        QCOMPARE(model.rate(), QString("30 fps"));
        QCOMPARE(model.sourceLabel(), QString("Test pattern"));
        QCOMPARE(surface->size(), screen.window->size());
        screen.capture("pattern");
        const auto id = screen.owner.state().id;
        screen.window->resize(1200, 800);
        QVERIFY(QTest::qWaitFor([&] { return surface->size() == QSizeF(1200, 800); }));
        screen.click("gridToggle");
        QVERIFY(QTest::qWaitFor([&] {
            auto* grid = screen.item("gridArea");
            return grid && grid->size() == QSizeF(1200, 675);
        }));
        screen.click("gridToggle");
        screen.click("hideVideoUi", true);
        QVERIFY(QTest::qWaitFor([&] { return !screen.item("liveHeader"); }));
        screen.click("pictureHost", true);
        QVERIFY(QTest::qWaitFor([&] { return screen.item("liveHeader") != nullptr; }));
        screen.click("videoFullscreen");
        QVERIFY(
            QTest::qWaitFor([&] { return screen.window->visibility() == QWindow::FullScreen; }));
        QTest::keyClick(screen.window, Qt::Key_Escape);
        QVERIFY(
            QTest::qWaitFor([&] { return screen.window->visibility() != QWindow::FullScreen; }));
        QCOMPARE(screen.window->visibility(), QWindow::Windowed);
        screen.window->resize(1280, 720);
        QVERIFY(QTest::qWaitFor([&] { return surface->size() == QSizeF(1280, 720); }));
        measure(screen);
        screen.click("liveRecord", true);
        QVERIFY(!model.busy());
        screen.click("confirmRecord", true);
        QVERIFY(QTest::qWaitFor([&] { return model.recording(); }));
        measure(screen);
        QVERIFY(QTest::qWaitFor(
            [&] { return model.recording() && model.timerText() != "00:00:00"; }, 3000));
        screen.click("hideVideoUi");
        QVERIFY(screen.item("minimalStop"));
        screen.click("pictureHost");
        screen.click("liveSettings");
        QVERIFY(QTest::qWaitFor([&] { return screen.item("performancePage") != nullptr; }));
        QVERIFY(screen.item("workspaceStop"));
        const auto time = model.timerText();
        const auto textures = surface->textureCount();
        QVERIFY(QTest::qWaitFor([&] { return model.timerText() != time; }));
        QVERIFY(surface->textureCount() <= textures + 1);
        const auto delivered = screen.owner.state().delivered;
        for (int index = 1; index <= 4; ++index) {
            screen.click("nav" + QString::number(index), index % 2 == 0);
            screen.rendered();
            QCOMPARE(screen.window->property("workspace").toInt(), index);
            QVERIFY(screen.item("workspaceStop"));
            QCOMPARE(screen.owner.state().id, id);
            QVERIFY(model.recording());
        }
        QVERIFY(QTest::qWaitFor([&] { return screen.owner.state().delivered > delivered + 3; }));
        screen.click("nav0");
        QVERIFY(QTest::qWaitFor([&] { return surface->textureCount() > textures + 1; }));
        QCOMPARE(screen.owner.state().id, id);
        QVERIFY(model.recording());
        screen.click("liveRecord");
        QVERIFY(QTest::qWaitFor([&] { return !model.busy(); }, 8000));
        QVERIFY(QTest::qWaitFor([&] { return model.library()->publications() == 1; }));
        QVERIFY(!model.recordFailed());
        QVERIFY(model.running());
        screen.click("openLibrary");
        screen.click("recentClip0");
        QVERIFY(QTest::qWaitFor([&] { return model.running() && screen.owner.state().id != id; }));
        QCOMPARE(model.sourceLabel(), QString("Playback"));
        const auto run = screen.owner.state().id;
        QVERIFY(model.library()->duration() > 1500);
        QVERIFY(QTest::qWaitFor([&] { return screen.item("playbackSeek") != nullptr; }));
        auto* endpoint = screen.window->findChild<video::Surface*>("liveSurface");
        QVERIFY(endpoint);
        const auto count = endpoint->textureCount();
        QVERIFY(QTest::qWaitFor([&] { return endpoint->textureCount() > count + 1; }));
        screen.capture("seek");
        screen.click("playbackSeek");
        QVERIFY(QTest::qWaitFor([&] { return screen.owner.state().id != run && model.running(); }));
        QVERIFY(screen.owner.state().latest->pts.has_value());
        const auto seek =
            std::chrono::duration_cast<std::chrono::milliseconds>(*screen.owner.state().latest->pts)
                .count();
        QVERIFY(std::abs(seek - model.library()->duration() / 2) < 400);
        const auto middle = screen.owner.state().id;
        emit model.library()->seekRequested(100);
        QVERIFY(
            QTest::qWaitFor([&] { return screen.owner.state().id != middle && model.running(); }));
        QVERIFY(screen.owner.state().latest->pts &&
                *screen.owner.state().latest->pts < std::chrono::milliseconds(500));
        screen.click("openLibrary");
        QVERIFY(QTest::qWaitFor(
            [&] { return !model.library()->busy() && model.library()->total() == 1; }));
        emit model.library()->deleteConfirmed(
            model.library()->items().first().toMap().value("key").toString());
        QVERIFY(model.library()->failed());
        QCOMPARE(QDir(dir.path()).entryList({"*.webm"}, QDir::Files).size(), 1);
        screen.click("closeLibrary");
        screen.click("liveMenu");
        screen.click("patternSource");
        QVERIFY(QTest::qWaitFor(
            [&] { return model.running() && model.sourceLabel() == "Test pattern"; }));
    }

    void restartAndFileActions()
    {
        QTemporaryDir root, data, out;
        const LiveOptions options{video::TestPattern{}, root.path(), false, data.path()};
        QString videoName;
        {
            Screen first(options);
            QVERIFY(first.show());
            auto& model = first.owner.model();
            QVERIFY(QTest::qWaitFor([&] { return model.running() && !model.space().isEmpty(); }));
            first.click("liveRecord");
            first.click("confirmRecord");
            QVERIFY(QTest::qWaitFor([&] { return model.recording(); }));
            first.click("openLibrary");
            QVERIFY(QTest::qWaitFor([&] { return !model.library()->busy(); }));
            QVERIFY(model.library()->items().isEmpty());
            QVERIFY(!first.item("deleteClip"));
            QVERIFY2(QTest::qWaitFor([&] { return model.timerText() == "00:00:02"; }),
                     qPrintable(model.recordLabel() + " " + model.timerText() + " " +
                                model.recordNotice()));
            first.click("minimalStop");
            QVERIFY(QTest::qWaitFor(
                [&] { return model.library()->publications() == 1 && !model.library()->busy(); },
                8000));
            QCOMPARE(model.library()->total(), 1);
            videoName = model.library()->items().first().toMap().value("name").toString();
            QVERIFY(QFileInfo::exists(root.filePath(videoName)));
        }
        const auto fixture = qEnvironmentVariable("GCS_LIVE_FIXTURE");
        if (!fixture.isEmpty())
            QVERIFY(QFile::copy(fixture, root.filePath("Alpine lake.mp4")));
        Screen screen(options);
        QVERIFY(screen.show());
        screen.window->resize(1280, 720);
        auto& model = screen.owner.model();
        auto* catalog = model.library();
        screen.click("openLibrary", true);
        QVERIFY(QTest::qWaitFor([&] { return !catalog->busy() && screen.item("recentClip0"); }));
        QVERIFY(catalog->used() >= 0 && catalog->used() <= 1);
        screen.capture("restart");
        screen.click("sortLibrary");
        screen.click("sortBy3");
        auto* search = screen.item("librarySearch");
        QVERIFY(search);
        search->setProperty("text", videoName.left(12));
        QVERIFY(QTest::qWaitFor([&] {
            return !catalog->busy() && catalog->total() == 1 &&
                   catalog->items().first().toMap().value("name").toString() == videoName;
        }));
        const auto row = catalog->items().first().toMap();
        QVERIFY(row.value("owned").toBool());
        QVERIFY(row.value("format").toString().contains("VP8"));
        screen.click("clipOptions0");
        screen.rendered();
        screen.click("exportClip");
        screen.rendered();
        auto* destination = screen.item("exportFolder");
        QVERIFY(destination);
        destination->setProperty("text", out.path());
        screen.click("exportClip");
        QVERIFY(QTest::qWaitFor([&] { return !catalog->busy(); }));
        QVERIFY2(!catalog->failed(), qPrintable(catalog->message()));
        QCOMPARE(QFileInfo(out.filePath(videoName)).size(),
                 QFileInfo(root.filePath(videoName)).size());
        screen.click("clipOptions0");
        screen.rendered();
        screen.capture("actions");
        screen.click("deleteClip");
        screen.rendered();
        auto* dialog = screen.window->findChild<QObject*>("deletionDialog");
        QVERIFY(dialog);
        QVERIFY(QTest::qWaitFor([&] { return dialog->property("opened").toBool(); }));
        screen.capture("deletion");
        QVERIFY(screen.item("confirmDeletion"));
        screen.click("dialogClose");
        QVERIFY(QFile::exists(root.filePath(videoName)));
        screen.click("clipOptions0");
        screen.rendered();
        screen.click("deleteClip");
        screen.rendered();
        screen.click("confirmDeletion");
        QVERIFY(QTest::qWaitFor([&] { return !catalog->busy(); }));
        QVERIFY2(!catalog->failed(), qPrintable(catalog->message()));
        QVERIFY(!QFile::exists(root.filePath(videoName)));
        QVERIFY(QFile::exists(out.filePath(videoName)));
        QCOMPARE(catalog->total(), 0);
    }

    void pagingAndRefresh()
    {
        QTemporaryDir root;
        const auto fixture = QCoreApplication::applicationDirPath() + "/fixture.webm";
        for (int i = 1; i <= 7; ++i)
            QVERIFY(QFile::copy(fixture, root.filePath(QString("movie-%1.webm").arg(i))));
        QFile corrupt(root.filePath("movie-8.webm"));
        QVERIFY(corrupt.open(QIODevice::WriteOnly));
        QCOMPARE(corrupt.write("broken"), 6);
        corrupt.close();
        Screen screen({video::TestPattern{}, root.path()});
        QVERIFY(screen.show());
        screen.window->resize(960, 540);
        QVERIFY(QTest::qWaitFor([&] { return screen.item("pictureHost")->width() == 960; }));
        auto* catalog = screen.owner.model().library();
        screen.click("openLibrary");
        QVERIFY(QTest::qWaitFor([&] { return !catalog->busy() && catalog->total() == 8; }));
        QCOMPARE(catalog->items().size(), 6);
        QCOMPARE(catalog->pages(), 2);
        screen.click("sortLibrary");
        screen.click("sortBy3");
        QVERIFY(QTest::qWaitFor([&] { return !catalog->busy(); }));
        screen.click("nextPage", true);
        QVERIFY(QTest::qWaitFor([&] { return !catalog->busy() && catalog->page() == 1; }));
        QCOMPARE(catalog->items().size(), 2);
        QVERIFY(screen.item("recentClip0")->isEnabled());
        QVERIFY(!screen.item("recentClip1")->isEnabled());
        screen.capture("invalid");
        QVERIFY(corrupt.remove());
        screen.click("refreshLibrary");
        QVERIFY(QTest::qWaitFor([&] { return !catalog->busy() && catalog->total() == 7; }));
        QCOMPARE(catalog->page(), 0);
        screen.click("clipOptions0");
        screen.rendered();
        QVERIFY(!screen.item("deleteClip"));
        QVERIFY(screen.item("exportClip"));
    }

    void consentAndVolume()
    {
        QTemporaryDir dir;
        const auto folder = dir.filePath("Recordings");
        Screen screen({video::TestPattern{}, folder, true});
        QVERIFY(screen.show());
        auto& model = screen.owner.model();
        QVERIFY(QTest::qWaitFor([&] { return model.running() && !model.space().isEmpty(); }));
        QVERIFY(!QDir(folder).exists());
        screen.click("openLibrary");
        QVERIFY(QTest::qWaitFor([&] { return !model.library()->busy(); }));
        QVERIFY(!model.library()->failed());
        QCOMPARE(model.library()->total(), 0);
        QVERIFY(!QDir(folder).exists());
        // An empty scan can finish before Qt Quick polishes the popup layout.
        // Hit-test only after the first rendered frame, then verify dismissal.
        screen.rendered();
        QSignalSpy hidden(model.library(), &LibraryModel::hidden);
        screen.click("closeLibrary");
        QVERIFY(
            QTest::qWaitFor([&] { return hidden.count() == 1 && !screen.item("closeLibrary"); }));
        screen.click("liveRecord");
        screen.click("dialogClose");
        QVERIFY(!model.busy());
        QVERIFY(!QDir(folder).exists());
        screen.click("liveRecord");
        screen.click("confirmRecord");
        QVERIFY(QTest::qWaitFor([&] { return model.recording(); }));
        QVERIFY(QDir(folder).exists());
        screen.owner.shutdown();
        QVERIFY(QTest::qWaitFor([&] { return !screen.owner.pending(); }, 8000));
        QVERIFY(QTest::qWaitFor([&] { return model.library()->publications() == 1; }));
        QCOMPARE(QDir(folder).entryList({"*.webm"}, QDir::Files).size(), 1);
    }

    void errorsAndRecovery()
    {
        QTemporaryDir dir;
        Screen screen({video::Clip{dir.filePath("missing.mp4").toStdString()}, dir.path()});
        QVERIFY(screen.show());
        auto& model = screen.owner.model();
        QVERIFY(QTest::qWaitFor([&] { return model.sourceFault(); }));
        QVERIFY(screen.item("noVideo"));
        QVERIFY(!screen.item("liveRecord")->isEnabled());
        screen.capture("unavailable");
        screen.click("useTestVideo");
        QVERIFY(QTest::qWaitFor([&] { return model.running(); }));
        // Lose the destination after the displayed free-space reading.
        QVERIFY(QTest::qWaitFor([&] { return !model.space().isEmpty(); }));
        QVERIFY(dir.remove());
        screen.click("liveRecord");
        screen.click("confirmRecord");
        QVERIFY(QTest::qWaitFor([&] { return model.recordFailed() && !model.busy(); }));
        QVERIFY(screen.item("videoNotice"));
        QCOMPARE(model.library()->publications(), 0);
        QVERIFY(model.running());
        const auto frames = screen.owner.state().delivered;
        QVERIFY(QTest::qWaitFor([&] { return screen.owner.state().delivered > frames; }));
    }

    void localPlayback()
    {
        const auto source = qEnvironmentVariable("GCS_LIVE_FIXTURE");
        QTemporaryDir dir;
        const auto input = source.isEmpty() ? video::Source(video::TestPattern{})
                                            : video::Source(video::Clip{source.toStdString()});
        Screen screen({input, dir.path()});
        QVERIFY(screen.show());
        auto& model = screen.owner.model();
        QVERIFY(QTest::qWaitFor([&] { return model.running() && !model.space().isEmpty(); }));
        QVERIFY(screen.window->setProperty("desktopMode", true));
        for (const auto size : {QSize(800, 480), QSize(1024, 600), QSize(960, 540),
                                QSize(1280, 720), QSize(1920, 1080)}) {
            const bool fixed = size.width() == 800 || size.width() == 1024;
            QVERIFY(screen.window->setProperty("fixedPreview", fixed));
            screen.window->resize(size);
            auto* surface = screen.window->findChild<video::Surface*>("liveSurface");
            QVERIFY(surface);
            const auto count = surface->textureCount();
            QVERIFY(QTest::qWaitFor([&] { return surface->textureCount() > count + 2; }));
            QCOMPARE(surface->size(), size);
            QVERIFY(screen.item("liveRecord")->width() >= 48);
            QCOMPARE(screen.item("videoFullscreen") == nullptr, fixed);
            screen.capture(QString::number(size.width()));
        }
        screen.click("liveRecord");
        auto* consent = screen.window->findChild<QObject*>("recordConsent");
        QVERIFY(consent);
        QVERIFY(QTest::qWaitFor(
            [&] { return consent->property("opened").toBool() && screen.item("confirmRecord"); }));
        QSignalSpy presented(screen.window, &QQuickWindow::frameSwapped);
        QVERIFY(presented.wait(1000));
        screen.capture("confirm");
        screen.click("confirmRecord");
        QVERIFY(
            QTest::qWaitFor([&] { return model.recording() && model.timerText() != "00:00:00"; }));
        screen.capture("recording");
        screen.click("hideVideoUi");
        screen.capture("minimal");
        screen.click("pictureHost");
        screen.click("liveMenu");
        screen.capture("menu");
        screen.click("openTelemetry");
        QVERIFY(screen.item("overview"));
        screen.click("workspaceStop");
        QVERIFY(QTest::qWaitFor([&] { return !model.busy(); }, 8000));
        QVERIFY(QTest::qWaitFor([&] { return model.library()->publications() == 1; }));
        auto* surface = screen.window->findChild<video::Surface*>("liveSurface");
        QVERIFY(surface);
        const auto hidden = surface->textureCount();
        screen.click("nav0");
        QVERIFY(QTest::qWaitFor([&] { return surface->textureCount() > hidden + 2; }));
        screen.click("openLibrary");
        QVERIFY(QTest::qWaitFor([&] { return screen.item("recentClip0") != nullptr; }));
        screen.capture("library");
    }
};
QTEST_MAIN(LiveUiTest)
#include "LiveUiTest.moc"
