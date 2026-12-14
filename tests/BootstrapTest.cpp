#include <gcs/Bootstrap.h>

#include <QtCore/QPointer>
#include <QtQml/QQmlApplicationEngine>
#include <QtQuick/QQuickWindow>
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
            QCOMPARE(engine.rootObjects().size(), 1);
        }
        QVERIFY(window.isNull());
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
