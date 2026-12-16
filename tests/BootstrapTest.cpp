#include <gcs/Bootstrap.h>

#include <QtCore/QPointer>
#include <QtQml/QQmlApplicationEngine>
#include <QtQuick/QQuickWindow>
#include <QtQuick/QSGRendererInterface>
#include <QtTest/QTest>

class BootstrapTest final : public QObject
{
    Q_OBJECT

private slots:
    void engineOwnsHiddenWindow()
    {
        QPointer<QQuickWindow> window;
        {
            QQmlApplicationEngine engine;
            const auto name = QStringLiteral("Bootstrap test");
            window = gcs::loadMainWindow(engine, name);
            QVERIFY(window);
            QCOMPARE(window->title(), name);
            QVERIFY(!window->isVisible());
            QVERIFY(window->property("animationsEnabled").toBool());
            QVERIFY(!window->isPersistentSceneGraph());
            QVERIFY(window->isPersistentGraphics());
            QCOMPARE(engine.rootObjects().size(), 1);
        }
        QVERIFY(window.isNull());
    }

    void launchProfile_data()
    {
        QTest::addColumn<QString>("name");
        QTest::addColumn<bool>("animations");
        QTest::addColumn<bool>("scene");
        QTest::addColumn<bool>("graphics");
        QTest::newRow("embedded") << QStringLiteral("embedded-efficiency") << false << false
                                  << false;
        QTest::newRow("balanced") << QStringLiteral("balanced") << true << false << true;
        QTest::newRow("high") << QStringLiteral("high-performance") << true << true << true;
    }

    void launchProfile()
    {
        QFETCH(QString, name);
        QFETCH(bool, animations);
        QFETCH(bool, scene);
        QFETCH(bool, graphics);
        const auto profile = gcs::parseProfile(name);
        QVERIFY(profile);
        QQmlApplicationEngine engine;
        auto* window = gcs::loadMainWindow(engine, name, nullptr, *profile);
        QVERIFY(window);
        QCOMPARE(window->property("animationsEnabled").toBool(), animations);
        QCOMPARE(window->isPersistentSceneGraph(), scene);
        QCOMPARE(window->isPersistentGraphics(), graphics);
        for (int cycle = 0; cycle < 2; ++cycle) {
            window->show();
            QVERIFY(QTest::qWaitForWindowExposed(window));
            if (qgetenv("QT_QUICK_BACKEND") == "software") {
                QCOMPARE(window->rendererInterface()->graphicsApi(),
                         QSGRendererInterface::Software);
            }
            window->hide();
            QVERIFY(QTest::qWaitFor([window] { return !window->isExposed(); }));
        }
    }

    void rejectsSecondRoot()
    {
        QQmlApplicationEngine engine;
        auto* original = gcs::loadMainWindow(engine, QStringLiteral("Original"));
        QVERIFY(original);

        QTest::ignoreMessage(QtCriticalMsg,
                             "Cannot load the shell into an engine with existing roots");
        QVERIFY(!gcs::loadMainWindow(engine, QStringLiteral("Duplicate")));
        QCOMPARE(engine.rootObjects().size(), 1);
        QCOMPARE(engine.rootObjects().first(), original);
        QCOMPARE(original->title(), QStringLiteral("Original"));
    }
};

QTEST_MAIN(BootstrapTest)
#include "BootstrapTest.moc"
