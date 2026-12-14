#include <gcs/Bootstrap.h>
#include <gcs/SessionRunner.h>
#include <gcs/infrastructure/Csv.h>
#include <gcs/services/Recording.h>
#include <gcs/services/Simulation.h>

#include <QtCore/QThread>
#include <QtQml/QQmlApplicationEngine>
#include <QtQuick/QQuickWindow>
#include <QtTest/QSignalSpy>
#include <QtTest/QTest>

#include <atomic>
#include <stdexcept>

using namespace gcs;
using namespace std::chrono_literals;

namespace
{
class ThrowingSource final : public Source
{
public:
    Result<Observation> readAt(Milliseconds, const std::stop_token&) override
    {
        throw std::runtime_error("provider fault");
    }
};
} // namespace

class IntegrationTest final : public QObject
{
    Q_OBJECT
private slots:
    void modelAndShellShareAnObservation()
    {
        SessionRunner runner;
        auto& model = runner.model();
        QQmlApplicationEngine engine;
        auto* window = loadMainWindow(engine, QStringLiteral("Session test"), &model);
        QVERIFY(window);
        QCOMPARE(window->property("session").value<QObject*>(), &model);
        QSignalSpy updates(&model, &SessionModel::snapshotChanged);
        QCOMPARE(runner.open(std::make_unique<Simulation>(Scenario::Invalid, 8)), Error::None);
        QVERIFY(QTest::qWaitFor([&] { return model.phase() == QStringLiteral("paused"); }, 5000));
        QCOMPARE(model.status().value("seed").toUInt(), 8U);
        QCOMPARE(model.status().value("scenario").toString(), QStringLiteral("invalid"));
        QCOMPARE(model.flight().value("timeMs").toLongLong(), 0);
        const auto published = updates.count();
        model.publish(runner.snapshot());
        QCOMPARE(updates.count(), published);
        QCOMPARE(runner.seek(2s), Error::None);
        QVERIFY(model.flight().isEmpty());
        QVERIFY(QTest::qWaitFor([&] { return model.phase() == QStringLiteral("paused"); }, 5000));
        QCOMPARE(model.cursorMs(), 2000);
        QCOMPARE(model.flight().value("positionValidity").toString(), QStringLiteral("invalid"));
        QVERIFY(!model.flight().contains("latitudeDeg"));
        QVERIFY(!model.flight().contains("speedMps"));
        QCOMPARE(model.status().value("sourceHealth").toString(), QStringLiteral("degraded"));
        runner.stop();
        QCOMPARE(model.phase(), QStringLiteral("idle"));
        QVERIFY(model.flight().isEmpty());
    }

    void seekBurstIsBounded()
    {
        SessionRunner runner;
        auto& model = runner.model();
        QCOMPARE(runner.open(std::make_unique<Simulation>()), Error::None);
        QVERIFY(QTest::qWaitFor([&] { return model.phase() == QStringLiteral("paused"); }, 5000));
        QSignalSpy updates(&model, &SessionModel::snapshotChanged);
        for (int i = 0; i <= 3000; ++i) {
            QCOMPARE(runner.seek(Milliseconds{i}), Error::None);
        }
        QCOMPARE(updates.count(), 1);
        QVERIFY(QTest::qWaitFor([&] { return model.phase() == QStringLiteral("paused"); }, 5000));
        QCOMPARE(model.cursorMs(), 3000);
        QCOMPARE(model.flight().value("timeMs").toLongLong(), 3000);
        QVERIFY(updates.count() <= 3);
        runner.stop();
    }

    void recordingAndRecovery()
    {
        SessionRunner runner;
        auto& model = runner.model();
        QCOMPARE(runner.open(std::make_unique<Recording>([](const std::stop_token& stop) {
            return parseRecordingCsv("invalid", stop);
        })),
                 Error::None);
        QVERIFY(QTest::qWaitFor([&] { return model.phase() == QStringLiteral("failed"); }, 5000));
        QCOMPARE(runner.snapshot().fault->code, Error::InvalidHeader);
        QVERIFY(!model.errorText().isEmpty());
        QVERIFY(model.flight().isEmpty());
        runner.stop();
        QCOMPARE(runner.open(std::make_unique<Recording>([](const std::stop_token& stop) {
            return parseRecordingCsv(
                "t_ms,lat_deg,lon_deg,alt_m,speed_mps,heading_deg,battery_pct\n"
                "0,,,,0,,\n1000,,,,1,,\n1050,,,,2,,",
                stop);
        })),
                 Error::None);
        QVERIFY(QTest::qWaitFor([&] { return model.phase() == QStringLiteral("paused"); }, 5000));
        QCOMPARE(model.status().value("kind").toString(), QStringLiteral("recording"));
        QVERIFY(model.errorText().isEmpty());
        QCOMPARE(model.flight().value("positionValidity").toString(), QStringLiteral("missing"));
        QVERIFY(model.flight().contains("speedMps"));
        QCOMPARE(runner.seek(1025ms), Error::None);
        QVERIFY(QTest::qWaitFor([&] { return model.phase() == QStringLiteral("paused"); }, 5000));
        QCOMPARE(model.flight().value("timeMs").toLongLong(), 1000);
        QCOMPARE(model.flight().value("ageMs").toLongLong(), 25);
        QCOMPARE(runner.play(), Error::None);
        QVERIFY(QTest::qWaitFor([&] { return model.phase() == QStringLiteral("ended"); }, 5000));
        QCOMPARE(model.cursorMs(), 1050);
        runner.stop();
    }

    void optionalSubsystemRecovers()
    {
        SessionRunner runner;
        auto& model = runner.model();
        QCOMPARE(runner.open(std::make_unique<Simulation>(Scenario::SubsystemFailure)),
                 Error::None);
        QVERIFY(QTest::qWaitFor([&] { return model.phase() == QStringLiteral("paused"); }, 5000));
        QCOMPARE(runner.seek(2s), Error::None);
        QVERIFY(QTest::qWaitFor(
            [&] { return model.status().value("diagnosticsFailureSimulated").toBool(); }, 5000));
        QVERIFY(!model.flight().isEmpty());
        QCOMPARE(runner.seek(3s), Error::None);
        QVERIFY(QTest::qWaitFor([&] { return model.phase() == QStringLiteral("paused"); }, 5000));
        QVERIFY(!model.status().value("diagnosticsFailureSimulated").toBool());
        runner.stop();
    }

    void cancellationIsCooperative()
    {
        const auto guiThread = QThread::currentThread();
        auto startedOffThread = std::make_shared<std::atomic<bool>>(false);
        SessionRunner runner;
        auto reader = [guiThread,
                       startedOffThread](const std::stop_token& stop) -> Result<RecordingRows> {
            startedOffThread->store(QThread::currentThread() != guiThread);
            std::atomic<bool> cancelled = false;
            std::stop_callback notify(stop, [&cancelled] {
                cancelled.store(true);
                cancelled.notify_one();
            });
            cancelled.wait(false);
            return Failure{Error::Cancelled};
        };
        QCOMPARE(runner.open(std::make_unique<Recording>(reader)), Error::None);
        QVERIFY(QTest::qWaitFor([&] { return startedOffThread->load(); }, 5000));
        runner.stop();
        runner.stop();
        QVERIFY(
            QTest::qWaitFor([&] { return runner.snapshot().status.phase == Phase::Idle; }, 5000));
        QVERIFY(!runner.snapshot().sample && !runner.snapshot().fault);
    }

    void providerException()
    {
        SessionRunner runner;
        QCOMPARE(runner.open(std::make_unique<ThrowingSource>()), Error::None);
        QVERIFY(
            QTest::qWaitFor([&] { return runner.snapshot().status.phase == Phase::Failed; }, 5000));
        QCOMPARE(runner.snapshot().fault->code, Error::SourceFailure);
        runner.stop();
    }
};

QTEST_MAIN(IntegrationTest)
#include "IntegrationTest.moc"
