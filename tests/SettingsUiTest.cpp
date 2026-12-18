#include <gcs/Bootstrap.h>
#include <gcs/SessionRunner.h>
#include <gcs/SettingsController.h>
#include <gcs/infrastructure/Preferences.h>
#include <gcs/services/Simulation.h>

#include <QtCore/QDir>
#include <QtCore/QTemporaryDir>
#include <QtQml/QQmlApplicationEngine>
#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickWindow>
#include <QtTest/QSignalSpy>
#include <QtTest/QTest>

using namespace gcs;

namespace
{
QQuickItem* findItem(QQuickItem* parent, const QString& name)
{
    if (parent->objectName() == name && parent->isVisible()) {
        return parent;
    }
    for (auto* child : parent->childItems()) {
        if (auto* match = findItem(child, name))
            return match;
    }
    return nullptr;
}

void click(QQuickWindow& window, const QString& name)
{
    // A Loader can expose its items before the first Column layout pass.
    QSignalSpy frame(&window, &QQuickWindow::frameSwapped);
    window.update();
    QVERIFY(QTest::qWaitFor([&] { return !frame.isEmpty(); }));
    auto* item = findItem(window.contentItem(), name);
    QVERIFY2(item && item->isEnabled(), qPrintable(name));
    QVERIFY2(item->width() >= 48 && item->height() >= 48, qPrintable(name));
    const auto pos = item->mapToScene({item->width() / 2, item->height() / 2}).toPoint();
    QVERIFY2(window.contentItem()->boundingRect().contains(pos), qPrintable(name));
    QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier, pos);
}

void capture(QQuickWindow& window, const QString& name)
{
    const auto path = qEnvironmentVariable("GCS_CAPTURE_DIR");
    if (path.isEmpty())
        return;
    const auto image = window.grabWindow();
    QVERIFY(!image.isNull());
    QVERIFY(image.save(QDir(path).filePath(name + ".png")));
}
} // namespace

class SettingsUiTest final : public QObject
{
    Q_OBJECT
private slots:
    void editingKeepsSession()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        auto store = std::make_shared<JsonSettings>(dir.filePath("preferences.json"));
        SettingsController settings(store, probeHardware);
        QSignalSpy ready(&settings, &SettingsController::ready);
        settings.start(PerformanceProfile::Efficiency);
        QVERIFY(QTest::qWaitFor([&] { return ready.count() == 1; }, 5000));
        SessionRunner session;
        QQmlApplicationEngine engine;
        QSignalSpy warnings(&engine, &QQmlEngine::warnings);
        auto& model = settings.model();
        auto* window = loadMainWindow(engine, QStringLiteral("Settings"), &session.model(),
                                      PerformanceProfile::Efficiency, &model);
        QVERIFY(window);
        settings.observeWindow(*window);
        window->show();
        QVERIFY(QTest::qWaitForWindowExposed(window));
        QVERIFY(
            QTest::qWaitFor([&] { return model.hardware().at(3) == QStringLiteral("Software"); }));
        auto* scenery = window->findChild<QQuickItem*>("scenery");
        QVERIFY(scenery);
        auto* nav = window->findChild<QQuickItem*>("navigation");
        QVERIFY(nav);
        QVERIFY(QTest::qWaitFor([&] { return scenery->property("status").toInt() == 1; }, 5000));
        QVERIFY(!findItem(window->contentItem(), "performancePage"));
        click(*window, "nav5");
        click(*window, "settingsTab3");
        QVERIFY(findItem(window->contentItem(), "aboutPanel"));
        capture(*window, "About");
        click(*window, "settingsTab0");
        QVERIFY(QTest::qWaitFor(
            [&] { return findItem(window->contentItem(), "performancePage") != nullptr; }, 5000));
        QVERIFY(QTest::qWaitFor([&] { return scenery->property("status").toInt() == 0; }, 5000));
        capture(*window, "Efficiency");
        click(*window, "profile0");
        QCOMPARE(model.profile(), 0);
        click(*window, "applySettings");
        QVERIFY(QTest::qWaitFor([&] { return !model.busy(); }, 5000));
        QVERIFY(!model.dirty());
        capture(*window, "Profiles");
        click(*window, "profile3");
        QVERIFY(model.dirty());
        click(*window, "discardSettings");
        QCOMPARE(model.profile(), 0);
        click(*window, "profile2");
        click(*window, "settingsTab1");
        QVERIFY(QTest::qWaitFor(
            [&] { return findItem(window->contentItem(), "choice0_0") != nullptr; }, 5000));
        click(*window, "choice0_0");
        QCOMPARE(model.profile(), 4);
        click(*window, "choice3_1");
        QVERIFY(model.restart());
        capture(*window, "Rendering");
        click(*window, "settingsTab2");
        QVERIFY(QTest::qWaitFor(
            [&] { return findItem(window->contentItem(), "choice4_1") != nullptr; }, 5000));
        capture(*window, "ResourcesOpen");
        click(*window, "choice4_1");
        QCOMPARE(model.choices().at(SettingsModel::Power), 1);
        capture(*window, "Resources");
        click(*window, "applySettings");
        QVERIFY(QTest::qWaitFor([&] { return !model.busy(); }, 5000));
        QVERIFY(!model.animations() && !model.keepPreview());
        QVERIFY(model.restart());
        QCOMPARE(settings.effective().backend, Backend::Platform);
        QCOMPARE(store->load().value.custom.backend, Backend::Software);
        click(*window, "nav0");
        QVERIFY(
            QTest::qWaitFor([&] { return !window->findChild<QObject*>("performancePage"); }, 5000));
        QVERIFY(QTest::qWaitFor([&] { return scenery->property("status").toInt() == 1; }, 5000));
        QCOMPARE(session.open(std::make_unique<Simulation>(), true), Error::None);
        QVERIFY(QTest::qWaitFor([&] { return session.model().cursorMs() > 0; }, 5000));
        const auto id = session.snapshot().status.sessionId;
        click(*window, "nav5");
        click(*window, "profile3");
        click(*window, "applySettings");
        QVERIFY(QTest::qWaitFor([&] { return !model.busy(); }, 5000));
        QVERIFY(model.keepSetup() && model.keepPreview() && model.animations());
        QVERIFY(!model.restart());
        click(*window, "nav1");
        QVERIFY(window->findChild<QObject*>("performancePage"));
        QVERIFY(QTest::qWaitFor([&] { return scenery->property("status").toInt() == 1; }, 5000));
        click(*window, "nav5");
        click(*window, "restoreDefaults");
        click(*window, "applySettings");
        QVERIFY(QTest::qWaitFor([&] { return !model.busy(); }, 5000));
        QCOMPARE(session.snapshot().status.sessionId, id);
        QCOMPARE(session.snapshot().status.phase, Phase::Playing);
        QCOMPARE(store->load().value, PerformanceSettings{});
        session.stop();
        QVERIFY(
            QTest::qWaitFor([&] { return session.snapshot().status.phase == Phase::Idle; }, 5000));
        click(*window, "themeButton");
        capture(*window, "Day");
        window->resize(960, 540);
        QVERIFY(QTest::qWaitFor([&] { return nav->width() == 960; }, 5000));
        capture(*window, "Compact");
        click(*window, "profile1");
        QCOMPARE(model.profile(), 1);
        window->resize(1920, 1080);
        QVERIFY(QTest::qWaitFor([&] { return nav->width() == 1920; }, 5000));
        click(*window, "themeButton");
        capture(*window, "FullHD");
        QCOMPARE(warnings.count(), 0);
    }
};
QTEST_MAIN(SettingsUiTest)
#include "SettingsUiTest.moc"
