#include <gcs/application/media/CapturePolicy.h>
#include <gcs/application/media/Lifecycle.h>
#include <gcs/domain/media/SourcePolicy.h>

#include <QtTest/QTest>

using namespace gcs::video;
using namespace std::chrono_literals;

class LifecycleTest final : public QObject
{
    Q_OBJECT
private slots:
    void freshnessAndAcquisition()
    {
        Snapshot state;
        state.phase = Phase::Running;
        state.latest = Observation{};
        const auto now = Clock::now();
        state.latest->arrival = now;
        QVERIFY(currentFrame(state, now + 499ms));
        QVERIFY(!currentFrame(state, now + 500ms));
        state.phase = Phase::Interrupted;
        QVERIFY(!currentFrame(state, now));
        QVERIFY(policy(Clip{"test.webm"}).naturalEnd);
        QVERIFY(!policy(Camera{}).seekable);
        QVERIFY(!policy(TestPattern{}).naturalEnd);
    }
    void localSourcesOnly()
    {
        QVERIFY(valid(Clip{"flight.mp4"}));
        QVERIFY(valid(Clip{"C:/Videos/flight.mp4"}));
        QVERIFY(!valid(Clip{"a://host/movie.mp4"}));
        QVERIFY(!valid(Clip{"C:/Videos/flight.mp4:stream"}));
        QVERIFY(!valid(Clip{"C:relative.mp4"}));
        QVERIFY(!valid(Clip{"1:/invalid"}));
        QVERIFY(valid(Camera{0}));
        QVERIFY(!valid(Camera{256}));
        QVERIFY(!valid(Clip{"file:///tmp/film.mp4"}));
        QVERIFY(!valid(Clip{"//remote/share"}));
        QVERIFY(!valid(Clip{"https://invalid/clip.webm"}));
        QVERIFY(!valid(Clip{std::string("a\0b", 3)}));
        QVERIFY(!valid(TestPattern{-2}));
    }

    void storageBudget()
    {
        constexpr auto minimum = closeReserve + writeWindow;
        QCOMPARE(admit(freeFloor, 0, videoQuota), Space::Denied);
        QCOMPARE(admit(freeFloor + minimum, 0, videoQuota), Space::Denied);
        QCOMPARE(admit(videoQuota, videoQuota - minimum, videoQuota), Space::Denied);
        QCOMPARE(admit(videoQuota, 0, minimum), Space::Denied);
        QCOMPARE(admit(freeFloor + minimum + 1, 0, videoQuota), Space::Warning);
        QCOMPARE(admit(videoQuota, 0, videoQuota), Space::Ready);
        Format source{1280, 720, 30, 1, 1, 1, 5120, "BGRx", "raw", "sRGB"};
        QVERIFY(encodable(source));
        QCOMPARE(framePeriod(source), 33333333ns);
        source.width = 1919;
        QVERIFY(!encodable(source));
        source.width = 1920;
        source.rateDenominator = 0;
        QVERIFY(!encodable(source));
    }

    void deadlines()
    {
        const Clock::time_point start{};
        Lifecycle session;
        session.open(start);
        QCOMPARE(session.state().phase, Phase::Opening);
        Observation frame{};
        frame.arrival = start + 1s;
        QVERIFY(session.receive(frame));
        QVERIFY(!session.state().latest->pts);
        QCOMPARE(session.state().phase, Phase::Running);
        session.check(start + 1500ms);
        QCOMPARE(session.state().phase, Phase::Stalled);
        frame.arrival += 1s;
        frame.pts = 0ns;
        QVERIFY(session.receive(frame));
        QCOMPARE(session.state().phase, Phase::Running);
        QVERIFY(session.state().latest->pts.has_value());
        frame.arrival += 5s;
        QVERIFY(!session.receive(frame));
        QCOMPARE(session.state().phase, Phase::Stopping);
        session.check(start + 10s);
        QVERIFY(session.state().overdue);
        session.released({}, false);
        QCOMPARE(session.state().phase, Phase::Interrupted);
        QCOMPARE(session.state().failure.code, Error::Timeout);
        QVERIFY(session.state().failure.retryable());
        session.open(start + 11s);
        QCOMPARE(session.state().id, 2U);
        QVERIFY(!session.state().latest);
        session.check(start + 16s);
        QCOMPARE(session.state().phase, Phase::Stopping);
    }

    void deviceLoss()
    {
        Lifecycle session;
        const auto now = Clock::now();
        session.open(now);
        Observation frame{};
        frame.arrival = now;
        QVERIFY(session.receive(frame));
        session.released({Error::SourceUnavailable, Stage::Input}, false);
        QCOMPARE(session.state().phase, Phase::Interrupted);
        QCOMPARE(session.state().failure.code, Error::Interrupted);
    }

    void retirementAndFormatChange()
    {
        Lifecycle session;
        const auto now = Clock::now();
        session.open(now);
        Observation frame{};
        frame.arrival = now;
        QVERIFY(session.receive(frame));
        ++frame.format.width;
        QVERIFY(!session.receive(frame));
        session.stop(now);
        session.open(now);
        QCOMPARE(session.state().id, 1U);
        session.released({Error::Interrupted, Stage::Input}, true);
        QCOMPARE(session.state().phase, Phase::Failed);
        QCOMPARE(session.state().failure.code, Error::UnsupportedFormat);
        QVERIFY(session.state().cleanupFailed);
        session.open(now);
        QVERIFY(!session.active());
    }
};

QTEST_GUILESS_MAIN(LifecycleTest)
#include "LifecycleTest.moc"
