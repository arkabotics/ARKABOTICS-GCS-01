#include <gcs/Bootstrap.h>
#include <gcs/LiveController.h>
#include <gcs/presentation/SettingsModel.h>

#include <QtCore/QDir>
#include <QtCore/QTemporaryDir>
#include <QtQml/QQmlApplicationEngine>
#include <QtQuick/QQuickWindow>
#include <QtTest/QSignalSpy>
#include <QtTest/QTest>

#include <algorithm>
#include <array>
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
    explicit Screen(LiveOptions options) : owner(std::move(options))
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

    void capture(const QString& name) const
    {
        const auto output = qEnvironmentVariable("GCS_LIVE_CAPTURE");
        if (output.isEmpty())
            return;
        const auto image = window->grabWindow();
        QVERIFY(!image.isNull());
        QVERIFY(image.save(QDir(output).filePath(name + ".png")));
    }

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
        QVERIFY(model.timerText() != "00:00:00");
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
        screen.click("nav0");
        QVERIFY(QTest::qWaitFor([&] { return surface->textureCount() > textures + 1; }));
        QCOMPARE(screen.owner.state().id, id);
        QVERIFY(model.recording());
        screen.click("liveRecord");
        QVERIFY(QTest::qWaitFor([&] { return !model.busy(); }, 8000));
        QCOMPARE(model.clips().size(), 1);
        QVERIFY(!model.recordFailed());
        QVERIFY(model.running());
        screen.click("openLibrary");
        screen.click("recentClip0");
        QVERIFY(QTest::qWaitFor([&] { return model.running() && screen.owner.state().id != id; }));
        QCOMPARE(model.sourceLabel(), QString("Playback"));
        screen.click("liveMenu");
        screen.click("patternSource");
        QVERIFY(QTest::qWaitFor(
            [&] { return model.running() && model.sourceLabel() == "Test pattern"; }));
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
        QCOMPARE(model.clips().size(), 1);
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
        QVERIFY(model.clips().isEmpty());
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
        for (const auto size : {QSize(960, 540), QSize(1280, 720), QSize(1920, 1080)}) {
            screen.window->resize(size);
            auto* surface = screen.window->findChild<video::Surface*>("liveSurface");
            QVERIFY(surface);
            const auto count = surface->textureCount();
            QVERIFY(QTest::qWaitFor([&] { return surface->textureCount() > count + 2; }));
            QCOMPARE(surface->size(), size);
            QVERIFY(screen.item("liveRecord")->width() >= 48);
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
        QCOMPARE(model.clips().size(), 1);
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
