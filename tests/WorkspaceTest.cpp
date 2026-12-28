#include <QtCore/QTemporaryDir>
#include <QtQml/QQmlApplicationEngine>
#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickWindow>
#include <QtTest/QSignalSpy>
#include <QtTest/QTest>
#include <cmath>
#include <gcs/Bootstrap.h>
#include <gcs/EventJournal.h>
#include <gcs/SessionRunner.h>
#include <gcs/SettingsController.h>
#include <gcs/infrastructure/EventStore.h>
#include <gcs/infrastructure/Preferences.h>
#include <gcs/presentation/HistoryModel.h>
#include <gcs/presentation/InputMonitor.h>
#include <gcs/presentation/SettingsModel.h>
#include <gcs/services/Recording.h>
#include <gcs/services/Simulation.h>
using namespace gcs;
using namespace std::chrono_literals;

namespace
{
QQuickItem* find(QQuickItem* item, const QString& name)
{
    if (!item->isVisible())
        return nullptr;
    if (item->objectName() == name)
        return item;
    for (auto* child : item->childItems())
        if (auto* found = find(child, name))
            return found;
    return nullptr;
}
void click(QQuickWindow& window, const QString& name)
{
    QSignalSpy spy(&window, &QQuickWindow::frameSwapped);
    window.update();
    QVERIFY(spy.wait(1500));
    auto* item = find(window.contentItem(), name);
    QVERIFY2(item && item->isEnabled(), qPrintable(name));
    const auto pos = item->mapToScene(item->boundingRect().center()).toPoint();
    QVERIFY(window.contentItem()->boundingRect().contains(pos));
    QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier, pos);
}
void capture(QQuickWindow& window, const QString& name)
{
    const auto directory = qEnvironmentVariable("GCS_CAPTURE_DIR");
    if (directory.isEmpty())
        return;
    QTest::qWait(80);
    QVERIFY(window.grabWindow().save(QDir(directory).filePath(name + ".png")));
}
} // namespace
class WorkspaceTest final : public QObject
{
    Q_OBJECT
private slots:
    void projectionAndReview()
    {
        QVERIFY(QLineF(HistoryModel::project({12.012, 77.012}), {600, 360}).length() < 0.01);
        QCOMPARE(HistoryModel::project({0, 0}), QPointF(-1, -1));
        SessionRunner runner;
        RecordingRows rows;
        for (int i = 0; i < 2100; ++i) {
            RawFields fields{};
            if (i != 150) {
                fields.latitudeDeg = 12.0;
                fields.longitudeDeg = 77.0 + i * 0.00001;
            }
            rows.push_back(validate(static_cast<std::uint64_t>(i), i * 50ms, fields));
        }
        auto source = std::make_unique<Recording>(
            [rows = std::move(rows)](const std::stop_token&) mutable { return std::move(rows); });
        QCOMPARE(runner.open(std::move(source)), Error::None);
        QVERIFY(QTest::qWaitFor([&] { return runner.snapshot().status.phase == Phase::Paused; }));
        HistoryModel map, history;
        map.setSession(&runner.model());
        history.setTable(true);
        history.setSession(&runner.model());
        QCOMPARE(history.pages(), 42);
        history.locate(10100);
        QCOMPARE(history.page(), 4);
        history.review(2);
        QVERIFY(QTest::qWaitFor([&] { return runner.snapshot().status.phase == Phase::Paused; }));
        QCOMPARE(runner.model().cursorMs(), 10100);
        QCOMPARE(map.paths().size(), 2);
        runner.model().reviewRequested(104950);
        QVERIFY(QTest::qWaitFor([&] { return runner.snapshot().status.phase == Phase::Ended; }));
        QCOMPARE(map.paths().size(), 2);
        qsizetype points = 0;
        for (const auto& path : map.paths())
            points += path.toList().size();
        QCOMPARE(points, 1999);
        QCOMPARE(map.geoPaths().size(), 2);
        QCOMPARE(map.geoMarker().toPointF(), QPointF(77.0 + 2099 * 0.00001, 12.0));
        runner.model().reviewRequested(1000);
        QVERIFY(QTest::qWaitFor([&] { return runner.snapshot().status.phase == Phase::Paused; }));
        QCOMPARE(map.paths().size(), 1);
        QCOMPARE(map.paths().first().toList().size(), 21);
        QCOMPARE(runner.play(), Error::None);
        runner.model().reviewRequested(1500);
        runner.model().reviewRequested(2500);
        QVERIFY(QTest::qWaitFor([&] { return runner.snapshot().status.phase == Phase::Paused; }));
        QCOMPARE(runner.model().cursorMs(), 2500);
        runner.stop();
        QVERIFY(map.paths().isEmpty());
        QVERIFY(map.geoPaths().isEmpty());
        QVERIFY(!map.geoMarker().isValid());
        QVERIFY(history.rows().isEmpty());
        history.review(0);
        QCOMPARE(runner.snapshot().status.phase, Phase::Idle);
    }
    void desktopShortcuts()
    {
        QQmlApplicationEngine engine;
        auto* window = loadMainWindow(engine, "Desktop shortcuts");
        QVERIFY(window);
        QVERIFY(window->setProperty("desktopMode", true));
        window->resize(800, 480);
        window->show();
        QVERIFY(QTest::qWaitForWindowExposed(window));
        window->requestActivate();
        QVERIFY(QTest::qWaitForWindowActive(window));
        QTest::keyClick(window, Qt::Key_4, Qt::ControlModifier);
        QVERIFY(QTest::qWaitFor([&] { return window->property("workspace").toInt() == 3; }));
        QTest::keyClick(window, Qt::Key_1, Qt::ControlModifier);
        QVERIFY(QTest::qWaitFor([&] { return window->property("workspace").toInt() == 0; }));
        QTest::keyClick(window, Qt::Key_F11);
        QVERIFY(QTest::qWaitFor([&] { return window->visibility() == QWindow::FullScreen; }));
        QTest::keyClick(window, Qt::Key_F11);
        QVERIFY(QTest::qWaitFor([&] { return window->visibility() == QWindow::Windowed; }));
        QVERIFY(window->setProperty("fixedPreview", true));
        QTest::keyClick(window, Qt::Key_F11);
        QCOMPARE(window->visibility(), QWindow::Windowed);
    }
    void inputLifetime()
    {
        QQuickWindow window;
        window.resize(800, 600);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        InputMonitor input;
        input.setTarget(&window);
        QTest::mousePress(&window, Qt::LeftButton, Qt::NoModifier, QPoint(400, 300));
        QCOMPARE(input.buttons(), 1);
        QCOMPARE(input.point(), QPointF(0.5, 0.5));
        QTest::mouseRelease(&window, Qt::LeftButton, Qt::NoModifier, QPoint(400, 300));
        QCOMPARE(input.buttons(), 0);
        QTest::keyPress(&window, Qt::Key_B);
        QCOMPARE(input.keys(), 1);
        QTest::keyPress(&window, Qt::Key_Right);
        QTest::keyPress(&window, Qt::Key_Up);
        QCOMPARE(input.stick(), QPoint(1, 1));
        QTest::keyRelease(&window, Qt::Key_Right);
        QCOMPARE(input.stick(), QPoint(0, 1));
        QFocusEvent loss(QEvent::FocusOut);
        QCoreApplication::sendEvent(&window, &loss);
        QCOMPARE(input.keys(), 0);
        QCOMPARE(input.stick(), QPoint());
        QCOMPARE(input.point(), QPointF(-1, -1));
        QTest::keyRelease(&window, Qt::Key_B);
        input.setTarget(nullptr);
        QTest::keyClick(&window, Qt::Key_B);
        QCOMPARE(input.activity(), QString("Waiting for local input"));
    }
    void eventBounds()
    {
        EventJournal journal({});
        auto& log = journal.model();
        for (int i = 0; i < 300; ++i)
            journal.record(EventCode::Loading, Subsystem::Source);
        QCOMPARE(log.pages(), 13);
        log.showPage(12);
        QCOMPARE(log.entries().size(), 16);
        log.filter(2, 60);
        QVERIFY(log.entries().isEmpty());
        journal.record(EventCode::SourceFailure, Subsystem::Source, Severity::Error);
        QCOMPARE(log.entries().size(), 1);
        log.toggleRequested();
        journal.record(EventCode::RecordingFailed, Subsystem::Media, Severity::Error);
        QCOMPARE(log.entries().size(), 1);
        log.toggleRequested();
        QVERIFY(log.enabled());
    }
    void eventStorage()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        auto store = localEvents(dir.path());
        if (!store) {
            EventJournal sessionOnly({});
            QVERIFY(sessionOnly.model().status().contains("Session only"));
            return;
        }
        {
            EventJournal journal(store);
            for (int i = 0; i < 300; ++i)
                journal.record(EventCode::Playing, Subsystem::Source, Severity::Info, 50ms);
            journal.shutdown();
            QVERIFY(QTest::qWaitFor([&] { return !journal.pending(); }));
            QVERIFY(journal.model().status().contains("Local history"));
        }
        EventJournal restored(store);
        QVERIFY(QTest::qWaitFor([&] { return !restored.pending(); }));
        QCOMPARE(restored.model().pages(), 13);
        QCOMPARE(restored.model().entries().at(1).toMap().value("offset").toString(),
                 QString("50 ms"));
        restored.shutdown();
        QVERIFY(QTest::qWaitFor([&] { return !restored.pending(); }));
        QVERIFY(QFileInfo(dir.filePath("events.sqlite")).size() <= 1048576);
    }
    void failedStorage()
    {
        QTest::ignoreMessage(QtWarningMsg, "Event history storage unavailable");
        EventJournal journal([](const Events&) -> std::optional<Events> { return {}; });
        QVERIFY(QTest::qWaitFor([&] { return !journal.pending(); }));
        QVERIFY(journal.model().status().contains("incomplete"));
        QVERIFY(!journal.model().entries().isEmpty());
    }
    void navigation()
    {
        QTest::failOnWarning(QRegularExpression(".*"));
        SessionRunner runner;
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        SettingsController controller(
            std::make_shared<JsonSettings>(directory.filePath("performance.json")), probeHardware);
        QSignalSpy ready(&controller, &SettingsController::ready);
        controller.start(PerformanceProfile::Balanced);
        QVERIFY(ready.wait(5000));
        auto& settings = controller.model();
        EventJournal journal(localEvents(directory.path()));
        journal.observe(runner.model(), settings, nullptr);
        QQmlApplicationEngine engine;
        auto* window =
            loadMainWindow(engine, "Workspace test", &runner.model(), PerformanceProfile::Balanced,
                           &settings, nullptr, &journal.model());
        QVERIFY(window);
        controller.observeWindow(*window);
        window->show();
        QVERIFY(QTest::qWaitForWindowExposed(window));
        QCOMPARE(runner.open(std::make_unique<Simulation>()), Error::None);
        QVERIFY(QTest::qWaitFor([&] { return runner.snapshot().status.phase == Phase::Paused; }));
        runner.model().reviewRequested(60000);
        QVERIFY(QTest::qWaitFor([&] { return runner.snapshot().status.phase == Phase::Paused; }));
        click(*window, "nav1");
        QPointer<QQuickItem> map = find(window->contentItem(), "mapPage");
        QVERIFY(map);
        QVERIFY(find(window->contentItem(), "positionMarker"));
        capture(*window, "Track");
        click(*window, "showTrail");
        auto* history = window->findChild<HistoryModel*>("trackModel");
        QVERIFY(history && history->paths().isEmpty());
        click(*window, "showTrail");
        QVERIFY(!history->paths().isEmpty());
        click(*window, "zoomIn");
        click(*window, "centerMap");
        QCOMPARE(find(window->contentItem(), "mapViewport")->property("zoom").toInt(), 2);
        click(*window, "nav2");
        QVERIFY(QTest::qWaitFor([&] { return !map; }));
        QVERIFY(find(window->contentItem(), "healthPage"));
        capture(*window, "Health");
        QVERIFY(window->property("monitor").toBool());
        click(*window, "healthSampling");
        QVERIFY(!window->property("monitor").toBool());
        click(*window, "healthSampling");
        QVERIFY(window->property("monitor").toBool());
        click(*window, "nav3");
        QVERIFY(find(window->contentItem(), "inputPage"));
        QVERIFY(!window->property("monitor").toBool());
        auto* input = window->findChild<InputMonitor*>("inputMonitor");
        QVERIFY(input);
        QVERIFY(QTest::qWaitFor([&] { return input->target() != nullptr; }));
        std::unique_ptr<QPointingDevice> device{QTest::createTouchDevice()};
        const QPoint point{425, 330};
        QTest::touchEvent(window, device.get()).press(0, point, window);
        QVERIFY(QTest::qWaitFor([&] { return input->contacts() == 1; }));
        capture(*window, "Inputs");
        auto* marker = find(window->contentItem(), "touchMarker");
        QVERIFY(marker);
        QCOMPARE(marker->mapToScene(marker->boundingRect().center()).toPoint(), point);
        QTest::touchEvent(window, device.get()).release(0, point, window);
        QVERIFY(QTest::qWaitFor([&] { return input->contacts() == 0; }));
        click(*window, "nav4");
        capture(*window, "Events");
        click(*window, "timelineTab");
        click(*window, "historyNext");
        capture(*window, "Rows");
        click(*window, "historyRow0");
        QVERIFY(QTest::qWaitFor([&] { return runner.snapshot().status.phase == Phase::Paused; }));
        QCOMPARE(runner.model().cursorMs(), 62500);
        QVERIFY(find(window->contentItem(), "mapPage"));
        click(*window, "nav0");
        QVERIFY(!find(window->contentItem(), "mapPage"));
        journal.shutdown();
        QVERIFY(QTest::qWaitFor([&] { return !journal.pending(); }));
        controller.shutdown();
    }
};
QTEST_MAIN(WorkspaceTest)
#include "WorkspaceTest.moc"
