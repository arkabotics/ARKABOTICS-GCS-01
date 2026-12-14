#include <gcs/application/Session.h>
#include <gcs/services/Simulation.h>

#include <QtTest/QTest>

using namespace gcs;
using namespace std::chrono_literals;

namespace
{
constexpr MonotonicTime start{};

void deliver(Session& session, Simulation& source, MonotonicTime now)
{
    const auto request = session.poll(now);
    QVERIFY(request);
    session.complete(*request, source.readAt(request->cursor), now);
}
} // namespace

class SessionTest final : public QObject
{
    Q_OBJECT

private slots:
    void exactPauseResumeAndEnd()
    {
        Simulation source;
        Session session;
        const auto& snapshot = session.snapshot();
        const auto& status = snapshot.status;
        QCOMPARE(session.play(start), Error::IllegalState);
        QCOMPARE(session.open(start), Error::None);
        QCOMPARE(session.open(start), Error::IllegalState);
        QCOMPARE(status.phase, Phase::Loading);
        deliver(session, source, start);
        QCOMPARE(status.phase, Phase::Paused);
        QCOMPARE(session.seek(120s, start), Error::OutOfRange);
        QCOMPARE(session.seek(-1ms, start), Error::OutOfRange);
        QCOMPARE(session.play(start), Error::None);
        deliver(session, source, start + 525ms);
        QVERIFY(status.cursor == 525ms && snapshot.sample->time == 500ms);
        QCOMPARE(session.pause(start + 775ms), Error::None);
        QVERIFY(!snapshot.sample);
        deliver(session, source, start + 800ms);
        QCOMPARE(status.phase, Phase::Paused);
        QVERIFY(!session.poll(start + 5800ms));
        QVERIFY(status.cursor == 775ms && snapshot.sample->time == 750ms);
        QCOMPARE(session.play(start + 5800ms), Error::None);
        deliver(session, source, start + 5900ms);
        QVERIFY(status.cursor == 875ms);
        deliver(session, source, start + 300s);
        QCOMPARE(status.phase, Phase::Ended);
        QVERIFY(status.cursor == 119950ms);
        QCOMPARE(session.play(start + 301s), Error::None);
        deliver(session, source, start + 301s);
        QCOMPARE(status.phase, Phase::Playing);
        QVERIFY(status.cursor == 0ms && snapshot.sample->sequence == 0);
    }

    void supersededRequestsDoNotPublish()
    {
        Simulation source;
        Session session;
        const auto& view = session.snapshot();
        QCOMPARE(session.open(start), Error::None);
        deliver(session, source, start);
        QCOMPARE(session.play(start), Error::None);
        QCOMPARE(session.seek(8s, start), Error::None);
        const auto old = session.poll(start).value();
        for (int i = 0; i <= 3000; ++i) {
            QCOMPARE(session.seek(Milliseconds{i}, start), Error::None);
            QVERIFY(!session.poll(start));
        }
        session.complete(old, source.readAt(8s), start);
        QVERIFY(!view.sample);
        QCOMPARE(view.discardedResponses, 1U);
        const auto current = session.poll(start).value();
        QVERIFY(current.cursor == 3s);
        session.complete(old, Failure{Error::SourceFailure}, start);
        QVERIFY(!session.poll(start));
        session.complete(current, source.readAt(3s), start);
        QCOMPARE(view.status.phase, Phase::Playing);
        QVERIFY(view.sample->time == 3s);
        QCOMPARE(view.discardedResponses, 2U);
    }

    void stopDuringLoadAndRetry()
    {
        Session session;
        const auto& state = session.snapshot();
        QCOMPARE(session.open(start), Error::None);
        const auto first = session.poll(start).value();
        session.stop();
        session.stop();
        QCOMPARE(state.status.phase, Phase::Stopping);
        QCOMPARE(session.open(start), Error::IllegalState);
        session.complete(first, Failure{Error::Cancelled}, start);
        QCOMPARE(state.status.phase, Phase::Idle);
        QVERIFY(!state.sample && !state.source && !state.fault);
        QCOMPARE(session.open(start), Error::None);
        const auto next = session.poll(start).value();
        QVERIFY(first.sessionId != next.sessionId);
        session.complete(first, Failure{Error::Interrupted}, start);
        QCOMPARE(state.status.phase, Phase::Loading);
        session.complete(next, Failure{Error::InvalidNumber, 12}, start);
        QCOMPARE(state.status.phase, Phase::Failed);
        QCOMPARE(state.fault->line, 12U);
        session.stop();
        QCOMPARE(state.status.phase, Phase::Idle);
    }

    void gapsAgeOnSessionTime()
    {
        Simulation source(Scenario::Missing);
        Session session;
        const auto& view = session.snapshot();
        QCOMPARE(session.open(start), Error::None);
        deliver(session, source, start);
        QCOMPARE(session.seek(2450ms, start), Error::None);
        deliver(session, source, start);
        QVERIFY(view.age() == 500ms && !view.stale());
        QVERIFY(!session.poll(start + 1h));
        QVERIFY(!view.stale());
        QCOMPARE(session.seek(2451ms, start + 1h), Error::None);
        deliver(session, source, start + 1h);
        QVERIFY(view.stale());
        QCOMPARE(view.sourceHealth.status, Health::Degraded);
        QCOMPARE(session.seek(4s, start + 1h), Error::None);
        deliver(session, source, start + 1h);
        QCOMPARE(view.sourceHealth.status, Health::Healthy);
    }

    void singleRowAndLoadTimeout()
    {
        Session session;
        const auto& state = session.snapshot();
        QCOMPARE(session.open(start), Error::None);
        const auto first = session.poll(start).value();
        session.complete(first,
                         Observation{{SourceKind::Recording, 0ms, 1, std::nullopt},
                                     validate(0, 0ms, {}),
                                     std::nullopt},
                         start);
        QCOMPARE(session.play(start), Error::None);
        QCOMPARE(state.status.phase, Phase::Ended);
        QVERIFY(!session.poll(start + 1s));
        session.stop();
        QCOMPARE(session.open(start + 2s), Error::None);
        const auto pending = session.poll(start + 2s).value();
        QVERIFY(!session.poll(start + 12s));
        QCOMPARE(state.fault->code, Error::Timeout);
        session.stop();
        session.complete(pending, Failure{Error::Cancelled}, start + 13s);
        QCOMPARE(state.status.phase, Phase::Idle);
    }

    void stallThenTimeout()
    {
        Simulation source;
        Session session;
        const auto& state = session.snapshot();
        QCOMPARE(session.open(start), Error::None);
        deliver(session, source, start);
        QCOMPARE(session.play(start), Error::None);
        const auto pending = session.poll(start + 1s).value();
        QVERIFY(!session.poll(start + 2s));
        QCOMPARE(state.sourceHealth.status, Health::Degraded);
        QVERIFY(!session.poll(start + 6s));
        QCOMPARE(state.status.phase, Phase::Failed);
        QCOMPARE(state.fault->code, Error::Timeout);
        session.complete(pending, source.readAt(1s), start + 7s);
        QVERIFY(!state.sample);
        QCOMPARE(state.status.phase, Phase::Failed);
    }

    void interruptedAndFutureDated()
    {
        Simulation source(Scenario::Interrupted);
        Session session;
        const auto& state = session.snapshot();
        QCOMPARE(session.open(start), Error::None);
        deliver(session, source, start);
        QCOMPARE(session.play(start), Error::None);
        deliver(session, source, start + 5s);
        QCOMPARE(state.status.phase, Phase::Failed);
        QCOMPARE(state.fault->code, Error::Interrupted);
        QVERIFY(!state.sample);
        session.stop();
        QCOMPARE(session.open(start + 6s), Error::None);
        const auto request = session.poll(start + 6s).value();
        session.complete(request, source.readAt(1s), start + 6s);
        QCOMPARE(state.fault->code, Error::InvalidResponse);
        QVERIFY(!state.sample);
    }
};

QTEST_APPLESS_MAIN(SessionTest)
#include "SessionTest.moc"
