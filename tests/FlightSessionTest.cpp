#include <QtTest/QTest>
#include <gcs/application/FlightSession.h>

using namespace gcs;
using namespace gcs::flight;
using namespace std::chrono_literals;

namespace
{
constexpr Binding first{AircraftId{1}, SessionId{1}, SourceId{3}};
constexpr Binding next{AircraftId{2}, SessionId{2}, SourceId{4}};
constexpr MonotonicTime start{1s};
class LocalFeed final : public TelemetrySource
{
public:
    Descriptor describe() const override
    {
        return {first, SourceKind::Simulation, true, true, false};
    }
    std::variant<Sample, Fault> next(std::stop_token token) override
    {
        if (token.stop_requested())
            return Fault{first, Issue::Cancelled, start};
        return Sample{
            first, 42, 100ms, start + 100ms, start + 200ms, {25.0, 75.0, 100.0, 5.0, 120.0, 80.0}};
    }
};
} // namespace

class FlightSessionTest final : public QObject
{
    Q_OBJECT
private slots:
    void sessionChange()
    {
        FlightSession owner;
        LocalFeed feed;
        const auto sample = std::get<Sample>(feed.next({}));
        QCOMPARE(owner.begin({}, start), Issue::InvalidBinding);
        QCOMPARE(owner.begin(feed.describe(), start), Issue::None);
        QCOMPARE(owner.accept(sample, start + 200ms), Issue::IllegalState);
        QCOMPARE(owner.connect(first, start), Issue::None);
        QCOMPARE(owner.connect(first, start), Issue::IllegalState);
        QCOMPARE(owner.accept(sample, start + 200ms), Issue::None);
        QCOMPARE(owner.fail({first, Issue::Interrupted, start + 300ms}), Issue::None);
        const auto interrupted = owner.snapshot(start + 300ms);
        QCOMPARE(interrupted.connection, Connection::Interrupted);
        QVERIFY(!interrupted.current);
        QCOMPARE(owner.begin(feed.describe(), start + 300ms), Issue::InvalidBinding);
        QCOMPARE(owner.begin({next, SourceKind::Live, true, false, false}, start + 300ms),
                 Issue::None);
        QCOMPARE(owner.connect(next, start + 300ms), Issue::None);
        QCOMPARE(owner.accept(sample, start + 400ms), Issue::WrongSession);
        QCOMPARE(owner.fail({first, Issue::Unavailable, start + 400ms}), Issue::WrongSession);
        QCOMPARE(owner.snapshot(start + 400ms).availability, Availability::Missing);
        QCOMPARE(owner.close(first, start + 500ms), Issue::WrongSession);
        QCOMPARE(owner.close(next, start + 299ms), Issue::InvalidTime);
        QCOMPARE(owner.snapshot(start + 500ms).connection, Connection::Available);
        QCOMPARE(owner.close(next, start + 500ms), Issue::None);
        QCOMPARE(owner.close(next, start + 500ms), Issue::IllegalState);
        QCOMPARE(owner.snapshot(start + 500ms).connection, Connection::Disconnected);
        std::stop_source cancel;
        cancel.request_stop();
        QCOMPARE(std::get<Fault>(feed.next(cancel.get_token())).issue, Issue::Cancelled);
    }
    void freshnessAndValidity()
    {
        FlightSession owner;
        LocalFeed feed;
        auto sample = std::get<Sample>(feed.next({}));
        QCOMPARE(owner.begin(feed.describe(), start), Issue::None);
        QCOMPARE(owner.connect(first, start), Issue::None);
        QCOMPARE(owner.accept(sample, start), Issue::InvalidTime);
        QCOMPARE(owner.accept(sample, start + 200ms), Issue::None);
        QCOMPARE(owner.close(first, start + 199ms), Issue::InvalidTime);
        QCOMPARE(owner.accept(sample, start + 300ms), Issue::Duplicate);
        --sample.sequence;
        QCOMPARE(owner.accept(sample, start + 400ms), Issue::OutOfOrder);
        const auto view = owner.snapshot(start + 600ms);
        QVERIFY(view.current);
        QCOMPARE(view.current->batteryPct.validity(), Validity::Missing);
        QCOMPARE(view.current->speedMps.value().value(), 5.0);
        QVERIFY(!owner.snapshot(start + 601ms).current);
        sample.sequence = 45;
        sample.received = start + 800ms;
        QCOMPARE(owner.accept(sample, start + 800ms), Issue::None);
        QCOMPARE(owner.snapshot(start + 800ms).availability, Availability::Stale);
        ++sample.sequence;
        sample.captured = start + 800ms;
        sample.fields.speedMps = -1;
        sample.fields.latitudeDeg.reset();
        QCOMPARE(owner.accept(sample, start + 800ms), Issue::InvalidMeasurement);
        const auto updated = owner.snapshot(start + 800ms);
        QVERIFY(updated.current);
        QCOMPARE(updated.current->position.validity(), Validity::Invalid);
        QVERIFY(!updated.current->speedMps.value());
        QVERIFY(updated.current->headingDeg.value());
    }
};
QTEST_GUILESS_MAIN(FlightSessionTest)
#include "FlightSessionTest.moc"
