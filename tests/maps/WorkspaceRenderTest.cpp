#include "../../src/app/MapBackendInfo.h"
#include <QtCore/QDateTime>
#include <QtCore/QElapsedTimer>
#include <algorithm>
#include <array>
#include <gcs/Bootstrap.h>
#include <gcs/PositionBridge.h>
#include <gcs/SessionRunner.h>
#include <gcs/application/PerformancePolicy.h>
#include <gcs/application/VehicleStateStore.h>
#include <gcs/presentation/HistoryModel.h>
#include <gcs/presentation/SettingsModel.h>
#include <gcs/services/Simulation.h>
#ifdef GCS_TEST_MAP_MEDIA
#include <gcs/LiveController.h>
#endif
#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QFileInfo>
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>
#include <QtCore/QPointer>
#include <QtCore/QStandardPaths>
#include <QtCore/QTemporaryDir>
#include <QtGui/QGuiApplication>
#include <QtQml/QQmlApplicationEngine>
#include <QtQuick/QQuickWindow>
#include <QtTest/QTest>

using namespace gcs;

class WorkspaceRenderTest final : public QObject
{
    Q_OBJECT
private slots:
    void benchmark();
    void verification();
    void workspace()
    {
        const auto mode = qEnvironmentVariable("GCS_MAP_TEST");
        const bool useAircraft = mode == "position" || mode == "cold";
        SessionRunner telemetry;
        SessionModel aircraft;
        flight::VehicleStateStore store(flight::AircraftId{7});
        const MonotonicTime start{Milliseconds{10000}};
        if (useAircraft)
            aircraft.publishLive(store.snapshot(start), start);
        else
            QCOMPARE(telemetry.open(std::make_unique<Simulation>(), true), Error::None);
        MapBackend backend;
        LiveModel* live = nullptr;
#ifdef GCS_TEST_MAP_MEDIA
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        LiveController video(
            {video::TestPattern{}, dir.filePath("clips"), true, dir.filePath("catalog")});
        if (mode == "exercise")
            live = &video.model();
#endif
        QQmlApplicationEngine engine;
        auto* window = loadMainWindow(engine, "Map workspace test",
                                      useAircraft ? &aircraft : &telemetry.model(),
                                      PerformanceProfile::Balanced, nullptr, live);
        QVERIFY(window);
        window->setProperty("mapBackend", QVariant::fromValue(&backend));
        window->resize(800, 480);
        window->show();
        QVERIFY(QTest::qWaitForWindowExposed(window));
        QCOMPARE(window->rendererInterface()->graphicsApi(), QSGRendererInterface::OpenGL);
#ifdef GCS_TEST_MAP_MEDIA
        if (live) {
            QVERIFY(video.attach(*window));
            QVERIFY(QTest::qWaitFor([&] { return video.hasVideoTexture() && live->running(); }));
            live->startRequested();
            QVERIFY(QTest::qWaitFor([&] { return live->recording(); }));
        }
#endif
        window->setProperty("workspace", 1);
        auto native = [&]() -> QQuickItem* {
            auto* page = window->findChild<QQuickItem*>("mapPage");
            return page ? page->property("surface").value<QQuickItem*>() : nullptr;
        };
        QVERIFY(QTest::qWaitFor([&] { return native() != nullptr; }));
        auto ready = [&] { return native() && native()->property("status").toString().isEmpty(); };
        auto ui = [&](const char* name) { return window->findChild<QQuickItem*>(name); };
        auto click = [&](const char* name) {
            auto* item = ui(name);
            QVERIFY(item && item->isVisible() && item->isEnabled());
            QTest::mouseClick(window, Qt::LeftButton, {},
                              item->mapToScene(item->boundingRect().center()).toPoint());
        };
        auto shot = [&](const char* name) {
            const auto path = qEnvironmentVariable("GCS_CAPTURE_DIR");
            if (!path.isEmpty())
                QVERIFY(window->grabWindow().save(QDir(path).filePath(name)));
        };
        auto availability = [&] { return native()->property("availability").toString(); };
        if (mode == "cold" || mode == "blocked") {
            QVERIFY(QTest::qWaitFor([&] { return native()->property("canRetry").toBool(); }, 7000));
            QCOMPARE(availability(), QStringLiteral("MAP UNAVAILABLE"));
            if (mode == "blocked")
                return;
            flight::ObservationFrame fix;
            fix.aircraft = flight::AircraftId{7};
            fix.boot = fix.sequence = 1;
            fix.sourceTime = UtcTime{Milliseconds{10000}};
            fix.fix = flight::Fix::ThreeD;
            fix.fields.latitudeDeg = -33.87;
            fix.fields.longitudeDeg = 151.21;
            fix.fields.headingDeg = 112.;
            QCOMPARE(store.accept(fix, start, fix.sourceTime), flight::Issue::None);
            aircraft.publishLive(store.snapshot(start), start);
            QVERIFY(ui("fallbackAircraft") && ui("fallbackAircraft")->isVisible());
            QCOMPARE(ui("fallbackAircraft")->rotation(), 112.);
            shot("no-basemap.png");
            QFile online(qEnvironmentVariable("GCS_FIXTURE_RESTORED"));
            QVERIFY(online.open(QIODevice::WriteOnly | QIODevice::NewOnly));
            online.close();
            click("cacheOnly");
            QVERIFY(QTest::qWaitFor([&] { return availability() == "ONLINE"; }, 12000));
            QCOMPARE(aircraft.heading(), QStringLiteral("112"));
            QVERIFY(native()->property("showMarker").toBool());
            return;
        }
        if (mode == "partial") {
            QVERIFY(QTest::qWaitFor(
                [&] { return native()->property("status").toString().contains("Missing cached"); },
                7000));
            QCOMPARE(availability(), QStringLiteral("PARTIAL COVERAGE"));
            shot("partial.png");
            return;
        }
        if (mode == "cancel") {
            QVERIFY(QTest::qWaitFor(
                [&] { return native()->property("status").toString().contains("Loading"); }));
            const auto observation = qEnvironmentVariable("GCS_FIXTURE_RESTORED");
            QVERIFY(QTest::qWaitFor([&] { return QFileInfo::exists(observation + ".pending"); }));
            QPointer<QQuickItem> old = native();
            window->setProperty("workspace", 0);
            QVERIFY(QTest::qWaitFor([&] { return !old; }));
            QVERIFY(QTest::qWaitFor([&] { return QFileInfo::exists(observation + ".closed"); }));
            QTest::qWait(1250);
            return;
        }
        if (mode == "cache") {
            QVERIFY(QTest::qWaitFor([&] { return native()->property("canRetry").toBool(); }));
            QVERIFY(native()->property("status").toString().contains("cache unavailable"));
            // The harness created this sentinel inside a private temporary directory.
            QFile sentinel(qEnvironmentVariable("GCS_FIXTURE_RESTORED") + ".cache");
            QVERIFY(sentinel.open(QIODevice::ReadOnly) && sentinel.readAll() == "cache-test");
            QVERIFY(sentinel.remove());
            click("retryMap");
        }
        if (mode == "recover" || mode == "tile-timeout") {
            QVERIFY(
                QTest::qWaitFor([&] { return native()->property("canRetry").toBool(); }, 47000));
            QVERIFY(native()->property("status").toString().contains(
                mode == "recover" ? "failed" : "timed out"));
            shot(mode == "recover" ? "resource-failure.png" : "tile-timeout.png");
            QCOMPARE(native()->property("attempts").toInt(), 3);
            QFile restored(qEnvironmentVariable("GCS_FIXTURE_RESTORED"));
            QVERIFY(restored.open(QIODevice::WriteOnly | QIODevice::NewOnly));
            restored.close();
            click("retryMap");
        }
        QVERIFY(QTest::qWaitFor([&] { return ready(); }, 12000));
        if (mode == "position") {
            QVERIFY(!native()->property("showMarker").toBool());
            flight::ObservationFrame f;
            f.aircraft = flight::AircraftId{7};
            f.boot = f.sequence = 1;
            f.sourceTime = UtcTime{Milliseconds{10000}};
            f.fix = flight::Fix::ThreeD;
            f.fields.latitudeDeg = 12.01;
            f.fields.longitudeDeg = 77.01;
            f.fields.headingDeg = 65.;
            f.fields.altitudeMslM = 243.8;
            f.fields.speedMps = 8.2;
            f.courseDeg = 120.;
            QCOMPARE(store.accept(f, start, f.sourceTime), flight::Issue::None);
            aircraft.publishLive(store.snapshot(start), start);
            QVERIFY(QTest::qWaitFor([&] { return native()->property("showMarker").toBool(); }));
            click("centerMap");
            auto* arrow = ui("overlayHeading");
            QVERIFY(arrow && arrow->isVisible());
            QVERIFY(QMetaObject::invokeMethod(native(), "gesture", Q_ARG(QPointF, QPointF{}),
                                              Q_ARG(double, 1.), Q_ARG(double, 25.),
                                              Q_ARG(QPointF, native()->boundingRect().center())));
            QVERIFY(QTest::qWaitFor(
                [&] { return std::abs(native()->property("bearing").toDouble()) > 1.; }));
            QVERIFY(QTest::qWaitFor([&] {
                return arrow->parentItem()->rotation() ==
                       65. - native()->property("bearing").toDouble();
            }));
            QCOMPARE(aircraft.heading(), QStringLiteral("065"));
            QVERIFY(QTest::qWaitFor(ready, 12000));
            QTest::qWait(250);
            shot("position-valid.png");
            const auto expired = start + Milliseconds{501};
            aircraft.publishLive(store.snapshot(expired), expired);
            QVERIFY(QTest::qWaitFor([&] { return !native()->property("showMarker").toBool(); }));
            QVERIFY(aircraft.heading().isEmpty());
            QTest::qWait(150);
            shot("position-stale.png");
            return;
        }
        if (mode == "restore") {
            QCOMPARE(native()->property("centerText").toString(),
                     qEnvironmentVariable("GCS_EXPECT_CENTER"));
            QCOMPARE(native()->property("scaleText").toString(),
                     qEnvironmentVariable("GCS_EXPECT_SCALE"));
            return;
        }
        QVERIFY(QTest::qWaitFor([&] { return native()->property("showMarker").toBool(); }));
        const auto before = native()->property("centerText");
        const auto scale = native()->property("scaleText");
        const auto point = native()->mapToScene(native()->boundingRect().center()).toPoint();
        // The fixture tile is green inside its ring. The style background is blue.
        const auto frame = window->grabWindow();
        int green = 0, blue = 0;
        for (int y = 0; y < frame.height(); y += 4)
            for (int x = 0; x < frame.width(); x += 4) {
                const auto color = frame.pixelColor(x, y);
                green += color == QColor("#47775c");
                blue += color == QColor("#374c6b");
            }
        QVERIFY2(green > 50 && blue > 50,
                 qPrintable(QString("fixture colors %1 / %2").arg(green).arg(blue)));
        if (mode == "switch") {
            click("cacheOnly");
            QVERIFY(QTest::qWaitFor([&] { return availability() == "CACHED"; }, 7000));
            QPointer<QQuickItem> old = native();
            window->setProperty("workspace", 0);
            QVERIFY(QTest::qWaitFor([&] { return !old; }));
            window->setProperty("workspace", 1);
            QVERIFY(QTest::qWaitFor([&] { return native() && availability() == "CACHED"; }, 7000));
            return;
        }
        if (mode == "warm" || mode == "cached" || mode == "rebuild") {
            const auto expected = mode == "cached" ? "CACHED" : "ONLINE";
            QVERIFY(QTest::qWaitFor([&] { return availability() == expected; }));
            if (mode == "cached") {
                QVERIFY(native()->property("cacheInfo").toString().contains("2025-01-01"));
                shot("cached.png");
            }
            if (mode == "rebuild")
                QVERIFY(native()->property("cacheInfo").toString().contains("rebuilt"));
        }
        if (mode != "exercise" && mode != "geometry")
            return;
        QTest::mousePress(window, Qt::LeftButton, {}, point);
        QTest::mouseMove(window, point + QPoint(18, 4), 15);
        QTest::mouseMove(window, point + QPoint(54, 12), 15);
        QTest::mouseRelease(window, Qt::LeftButton, {}, point + QPoint(54, 12));
        QVERIFY(QTest::qWaitFor([&] { return native()->property("centerText") != before; }));
        QTest::wheelEvent(window, point, {0, 120});
        QVERIFY(QTest::qWaitFor([&] { return native()->property("scaleText") != scale; }));
        auto* touch = QTest::createTouchDevice();
        auto gesture = QTest::touchEvent(window, touch, false);
        gesture.press(0, point - QPoint(45, 0), window)
            .press(1, point + QPoint(45, 0), window)
            .commit();
        for (int step = 1; step <= 4; ++step) {
            const QPoint offset(45 + step * 7, step * 6);
            gesture.move(0, point - offset, window).move(1, point + offset, window).commit();
            QTest::qWait(20);
        }
        gesture.release(0, point - QPoint(73, 24), window)
            .release(1, point + QPoint(73, 24), window)
            .commit();
        const auto config =
            QDir(QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation))
                .filePath("map.json");
        auto saved = [&] {
            QFile file(config);
            if (!file.open(QIODevice::ReadOnly))
                return QJsonObject{};
            return QJsonDocument::fromJson(file.readAll()).object();
        };
        QVERIFY(QTest::qWaitFor([&] { return std::abs(saved().value("bearing").toDouble()) > 2; }));
        click("northUp");
        QVERIFY(QTest::qWaitFor(
            [&] { return std::abs(saved().value("bearing").toDouble(999)) < 0.001; }));
        click("centerMap");
        QVERIFY(QTest::qWaitFor([&] {
            return QLineF(native()->property("marker").toPointF(),
                          native()->boundingRect().center())
                       .length() < 3;
        }));
        click("zoomOut");
        click("showTrail");
        QVERIFY(QTest::qWaitFor([&] { return native()->property("paths").toList().isEmpty(); }));
        click("showTrail");
        QVERIFY(QTest::qWaitFor([&] { return !native()->property("paths").toList().isEmpty(); }));
        const auto center = native()->property("centerText").toString();
        const auto restoredScale = native()->property("scaleText").toString();
        qInfo().noquote() << "RESTORE" << center << "|" << restoredScale;
        shot("native-vector-fixture.png");
#ifdef GCS_TEST_MAP_MEDIA
        const auto delivered = video.state().delivered;
        if (live) {
            QVERIFY2(live->recording(), video::name(video.recordingState().error));
        }
#endif
        for (int i = 1; i <= 20; ++i) {
            QPointer<QQuickItem> old = native();
            window->setProperty("workspace", 0);
            QVERIFY(QTest::qWaitFor([&] { return !old; }));
            QTest::qWait(80);
            if (i % 5 == 0) {
                QFile rss("/proc/self/status");
                if (rss.open(QIODevice::ReadOnly))
                    for (const auto& line : rss.readAll().split('\n'))
                        if (line.startsWith("VmRSS:"))
                            qInfo() << "closed" << i << line;
            }
            window->setProperty("workspace", 1);
            QVERIFY(QTest::qWaitFor([&] { return ready(); }));
            QCOMPARE(native()->property("centerText").toString(), center);
            QCOMPARE(native()->property("scaleText").toString(), restoredScale);
        }
#ifdef GCS_TEST_MAP_MEDIA
        if (live) {
            window->setProperty("workspace", 0);
            QVERIFY(video.state().delivered > delivered);
            QVERIFY(live->recording());
            live->stopRequested();
            QVERIFY(QTest::qWaitFor([&] { return !live->busy(); }, 15000));
            QCOMPARE(video.recordingState().phase, video::CapturePhase::Saved);
            const auto artifact = video.recordingState().artifact;
            qInfo() << "verified frames" << artifact.frames << "bytes" << artifact.bytes
                    << "stop to publication ms"
                    << video.recordingState().timings.stopToPublication.count();
            QVERIFY(QTest::qWaitFor([&] { return live->library()->publications() == 1; }));
            live->library()->browseRequested("", 0, 0, true, false);
            QVERIFY(QTest::qWaitFor([&] { return live->library()->items().size() == 1; }));
            live->library()->playRequested(
                live->library()->items().front().toMap().value("key").toString());
            QVERIFY(QTest::qWaitFor(
                [&] { return live->sourceLabel() == "Playback" && live->running(); }));
            video.shutdown();
            QVERIFY(QTest::qWaitFor([&] { return !video.pending(); }));
        }
#endif
    }
};
#include "MapBenchmark.inc"
#include "MapVerification.inc"
QTEST_MAIN(WorkspaceRenderTest)
#include "WorkspaceRenderTest.moc"
