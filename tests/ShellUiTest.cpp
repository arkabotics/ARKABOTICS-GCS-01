#include <gcs/Bootstrap.h>
#include <gcs/SessionRunner.h>
#include <gcs/services/Simulation.h>

#include <QtCore/QDir>
#include <QtQml/QQmlApplicationEngine>
#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickWindow>
#include <QtTest/QTest>

using namespace gcs;
using namespace std::chrono_literals;

namespace
{
void click(QQuickWindow& window, const QString& name)
{
    auto* item = window.findChild<QQuickItem*>(name);
    QVERIFY2(item, qPrintable(name));
    QVERIFY(item->isVisible() && item->isEnabled());
    const auto point = item->mapToScene(item->boundingRect().center()).toPoint();
    QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier, point);
}

// Optional review artifacts come from the same native window as the layout checks.
void capture(QQuickWindow& window, const QString& name)
{
    const auto path = qEnvironmentVariable("GCS_CAPTURE_DIR");
    if (path.isEmpty()) {
        return;
    }
    const QImage image = window.grabWindow();
    QVERIFY(!image.isNull());
    QVERIFY(image.save(QDir(path).filePath(name + ".png")));
}
} // namespace

class ShellUiTest final : public QObject
{
    Q_OBJECT

private slots:
    void playbackAndTheme()
    {
        SessionRunner runner([] { return std::make_unique<Simulation>(Scenario::Normal, 42); });
        QQmlApplicationEngine engine;
        auto* window = loadMainWindow(engine, QStringLiteral("ARKABOTICS GCS-01"), &runner.model());
        QVERIFY(window);
        window->show();
        QVERIFY(QTest::qWaitForWindowExposed(window));
        auto* scenery = window->findChild<QQuickItem*>("scenery");
        QVERIFY(scenery);
        QVERIFY(QTest::qWaitFor([&] { return scenery->property("progress").toReal() == 1.0; }));
        QCOMPARE(scenery->property("status").toInt(), 1);
        capture(*window, "Idle");
        auto* altitude = window->findChild<QQuickItem*>("altitude");
        QVERIFY(altitude);
        QVERIFY(altitude->property("reading").toString().isEmpty());
        click(*window, "playbackButton");
        QVERIFY(QTest::qWaitFor([&] { return runner.snapshot().status.phase == Phase::Playing; }));
        QVERIFY(QTest::qWaitFor([&] { return runner.model().cursorMs() >= 100; }));
        QCOMPARE(altitude->property("reading").toString(), runner.model().altitude());
        QVERIFY(!runner.model().altitude().isEmpty());
        capture(*window, "View");
        const auto initialSession = runner.snapshot().status.sessionId;
        const auto firstTime = runner.model().cursorMs();
        auto* navigation = window->findChild<QQuickItem*>("navigation");
        QVERIFY(navigation);
        // Exercise real hit testing over the second and first sixths of the bar.
        const auto navigate = [&](int index) {
            const auto position = navigation->mapToScene(
                {(index + 0.5) * navigation->width() / 6, navigation->height() / 2});
            QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, position.toPoint());
        };
        navigate(1);
        QCOMPARE(window->property("workspace").toInt(), 1);
        QVERIFY(QTest::qWaitFor([&] { return runner.model().cursorMs() > firstTime; }));
        capture(*window, "Map");
        navigate(0);
        QCOMPARE(window->property("workspace").toInt(), 0);
        QCOMPARE(runner.snapshot().status.sessionId, initialSession);
        QCOMPARE(altitude->property("reading").toString(), runner.model().altitude());
        click(*window, "playbackButton");
        QVERIFY(QTest::qWaitFor([&] { return runner.snapshot().status.phase == Phase::Paused; }));
        const auto frozen = runner.model().cursorMs();
        const auto session = runner.snapshot().status.sessionId;
        window->resize(1920, 1080);
        auto* nav = window->findChild<QQuickItem*>("navigation");
        QVERIFY(nav);
        QVERIFY(QTest::qWaitFor([&] { return nav->width() == 1920; }));
        click(*window, "themeButton");
        QVERIFY(QTest::qWaitFor([&] { return window->color() == QColor("#e5e9ee"); }));
        capture(*window, "Day");
        QCOMPARE(runner.model().cursorMs(), frozen);
        click(*window, "playbackButton");
        QVERIFY(QTest::qWaitFor([&] { return runner.model().cursorMs() > frozen; }));
        QCOMPARE(runner.snapshot().status.sessionId, session);
        click(*window, "detailsButton");
        auto* dialog = window->findChild<QObject*>("sessionDialog");
        QVERIFY(dialog);
        QVERIFY(QTest::qWaitFor([&] { return dialog->property("opened").toBool(); }));
        capture(*window, "Details");
        click(*window, "dialogAction");
        QVERIFY(QTest::qWaitFor([&] { return runner.snapshot().status.phase == Phase::Idle; }));
        QVERIFY(altitude->property("reading").toString().isEmpty());
    }

    void failedSessionCanBeCleared()
    {
        SessionRunner runner;
        QQmlApplicationEngine engine;
        auto* window = loadMainWindow(engine, QStringLiteral("Shell"), &runner.model());
        QVERIFY(window);
        window->show();
        QVERIFY(QTest::qWaitForWindowExposed(window));
        auto* banner = window->findChild<QQuickItem*>("notice");
        QVERIFY(banner);
        QCOMPARE(runner.open(std::make_unique<Simulation>(Scenario::Interrupted)), Error::None);
        QVERIFY(QTest::qWaitFor([&] { return runner.snapshot().status.phase == Phase::Paused; }));
        QCOMPARE(runner.seek(5s), Error::None);
        QVERIFY(QTest::qWaitFor([&] { return banner->isVisible() && banner->height() > 0; }));
        QVERIFY(banner->property("critical").toBool());
        QCOMPARE(banner->property("message").toString(), runner.model().errorText());
        QVERIFY(runner.model().speed().isEmpty());
        auto* scenery = window->findChild<QQuickItem*>("scenery");
        QVERIFY(scenery);
        QVERIFY(QTest::qWaitFor([&] { return scenery->property("status").toInt() == 1; }));
        capture(*window, "Interrupted");
        click(*window, "playbackButton");
        QCOMPARE(runner.snapshot().status.phase, Phase::Idle);
        QVERIFY(!banner->isVisible());
    }

    void readoutSemantics()
    {
        SessionModel model;
        Snapshot current;
        current.status.revision = 1;
        current.sample = validate(0, 0ms, {0, 0, 0, 0, 359.9, 0});
        model.publish(current);
        QCOMPARE(model.heading(), QStringLiteral("000"));
        QCOMPARE(model.battery(), QStringLiteral("0"));
        QCOMPARE(model.speed(), QStringLiteral("0.0"));
        ++current.status.revision;
        current.sample = validate(1, 0ms, {0, 0, 0, -1, 74.8, std::nullopt});
        model.publish(current);
        QCOMPARE(model.heading(), QStringLiteral("075"));
        QCOMPARE(model.speed(), QStringLiteral("Invalid"));
        QVERIFY(model.battery().isEmpty());
        QVERIFY(!model.notice().isEmpty());
        ++current.status.revision;
        current.status.cursor = 65s;
        model.publish(current);
        QCOMPARE(model.elapsedText(), QStringLiteral("01:05"));
        QVERIFY(model.heading().isEmpty());
        QVERIFY(model.notice().contains("Stale"));
        current.fault = Failure{Error::InvalidTime, 4};
        ++current.status.revision;
        model.publish(current);
        QVERIFY(model.notice().endsWith("line 4"));
    }
};

QTEST_MAIN(ShellUiTest)
#include "ShellUiTest.moc"
