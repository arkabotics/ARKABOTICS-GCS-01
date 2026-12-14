#include <gcs/infrastructure/Csv.h>
#include <gcs/services/Recording.h>
#include <gcs/services/Simulation.h>

#include <QtTest/QTest>

#include <limits>
#include <utility>

using namespace gcs;
using namespace std::chrono_literals;

namespace
{
constexpr auto header = "t_ms,lat_deg,lon_deg,alt_m,speed_mps,heading_deg,battery_pct\r\n";

Recording recording(std::string csv)
{
    return Recording([bytes = std::move(csv)](const std::stop_token& stop) {
        return parseRecordingCsv(bytes, stop);
    });
}
} // namespace

class SourceTest final : public QObject
{
    Q_OBJECT

private slots:
    void fieldValidity()
    {
        const auto sample = validate(41, 50ms, {-90, 180, -5, 0, 0, 100});
        QVERIFY(!hasInvalidField(sample));
        QVERIFY(sample.speedMps.value() == 0.0);
        QVERIFY(sample.altitudeMslM.value() == -5.0);
        QCOMPARE(sample.sequence, 41U);

        const auto empty = validate(0, 0ms, {});
        QCOMPARE(empty.position.validity(), Validity::Missing);
        QCOMPARE(empty.batteryPct.validity(), Validity::Missing);
        QVERIFY(!empty.batteryPct.value());

        const auto invalid = validate(
            0, 0ms, {1, std::nullopt, std::numeric_limits<double>::infinity(), -0.1, 360, -1});
        QCOMPARE(invalid.position.validity(), Validity::Invalid);
        QCOMPARE(invalid.altitudeMslM.validity(), Validity::Invalid);
        QCOMPARE(invalid.speedMps.validity(), Validity::Invalid);
        QCOMPARE(invalid.headingDeg.validity(), Validity::Invalid);
        QCOMPARE(invalid.batteryPct.validity(), Validity::Invalid);
        QVERIFY(!invalid.headingDeg.value());
    }

    void clearsHeldInput()
    {
        LocalInputState input;
        input.heldButtons = 7;
        input.updatePointer({-1, 0.5}, MonotonicTime{});
        QCOMPARE(input.pointer.validity(), Validity::Invalid);
        input.updatePointer({0.25, 1}, MonotonicTime{} + 1s);
        QCOMPARE(input.pointer.validity(), Validity::Valid);
        input.clear(MonotonicTime{} + 5s);
        QVERIFY(!input.pointer.value());
        QCOMPARE(input.heldButtons, 0U);
        QCOMPARE(input.sequence, 3U);
        QVERIFY(input.capturedAt == MonotonicTime{} + 5s);
    }

    void indexAndSeedAreRepeatable()
    {
        Simulation a(Scenario::Normal, 42);
        Simulation b(Scenario::Normal, 42);
        Simulation other(Scenario::Normal, 43);
        for (int i = 0; i < 2400; ++i) {
            const auto time = i * 50ms;
            const auto value = a.readAt(time);
            const auto& observation = std::get<Observation>(value);
            QCOMPARE(observation.sample.sequence, static_cast<std::uint64_t>(i));
            QVERIFY(observation.sample.time == time);
            QVERIFY(observation.source.duration == 119950ms);
            QVERIFY(!hasInvalidField(observation.sample));
            static_cast<void>(b.readAt(119950ms - time));
            QVERIFY(value == b.readAt(time));
        }
        QVERIFY(std::get<Observation>(a.readAt(0ms)).sample !=
                std::get<Observation>(other.readAt(0ms)).sample);
        const auto first = std::get<Observation>(a.readAt(0ms)).sample;
        QCOMPARE(first.position.value()->latitudeDeg, 12.00042);
        QCOMPARE(first.position.value()->longitudeDeg, 77.0);
        QCOMPARE(*first.speedMps.value(), 5.42);
        QCOMPARE(*first.headingDeg.value(), 42.0);
        QVERIFY(a.readAt(1049ms) == a.readAt(1000ms));
        QCOMPARE(std::get<Failure>(a.readAt(120s)).code, Error::OutOfRange);
    }

    void deterministicFaults()
    {
        Simulation missing(Scenario::Missing);
        Simulation delayed(Scenario::Delayed);
        Simulation invalid(Scenario::Invalid);
        Simulation interrupted(Scenario::Interrupted);
        Simulation degraded(Scenario::SubsystemFailure);
        QVERIFY(std::get<Observation>(missing.readAt(2999ms)).sample.time == 1950ms);
        QCOMPARE(std::get<Observation>(missing.readAt(3s)).sample.position.validity(),
                 Validity::Missing);
        QCOMPARE(std::get<Observation>(missing.readAt(4s)).sample.position.validity(),
                 Validity::Valid);
        QVERIFY(std::get<Observation>(delayed.readAt(2500ms)).sample.time == 2250ms);
        const auto observation = std::get<Observation>(invalid.readAt(2s));
        QVERIFY(hasInvalidField(observation.sample));
        QVERIFY(observation.sample.headingDeg.value());
        QVERIFY(!observation.sample.position.value());
        QVERIFY(!hasInvalidField(std::get<Observation>(invalid.readAt(3s)).sample));
        QCOMPARE(std::get<Failure>(interrupted.readAt(5s)).code, Error::Interrupted);
        QVERIFY(std::get<Observation>(degraded.readAt(2s)).simulatedFailure ==
                Subsystem::Diagnostics);
        QVERIFY(!std::get<Observation>(degraded.readAt(3s)).simulatedFailure);
    }

    void playbackUsesPredecessor()
    {
        auto source =
            recording(std::string(header) + "0,,,,,,\r\n1000,10,20,5,0,270,0\r\n1050,,,,,,");
        const auto first = source.readAt(1025ms);
        const auto& observation = std::get<Observation>(first);
        QVERIFY(observation.sample.time == 1s);
        QCOMPARE(observation.sample.sequence, 1U);
        QVERIFY(observation.sample.batteryPct.value() == 0.0);
        QCOMPARE(std::get<Observation>(source.readAt(1050ms)).sample.batteryPct.validity(),
                 Validity::Missing);
        QVERIFY(source.readAt(1025ms) == first);
        QVERIFY(std::get<Observation>(source.readAt(999ms)).sample.time == 0ms);
        QCOMPARE(std::get<Failure>(source.readAt(-1ms)).code, Error::OutOfRange);
        QCOMPARE(std::get<Failure>(source.readAt(1051ms)).code, Error::OutOfRange);
    }

    void rejectsWholeRecording()
    {
        const auto valid = std::string(header) + "0,,,,,,\n";
        const auto check = [](const std::string& bytes, Error error, std::size_t line) {
            auto source = recording(bytes);
            const auto result = source.readAt(0ms);
            QVERIFY(std::holds_alternative<Failure>(result));
            QCOMPARE(std::get<Failure>(result).code, error);
            QCOMPARE(std::get<Failure>(result).line, line);
        };
        check("", Error::EmptyRecording, 0);
        check("bad header\n", Error::InvalidHeader, 1);
        check(header, Error::EmptyRecording, 0);
        check(std::string(header) + "1,,,,,,", Error::InvalidTime, 2);
        check(valid + "0,,,,,,", Error::InvalidTime, 3);
        check(valid + "3600001,,,,,,", Error::InvalidTime, 3);
        check(valid + "1,1", Error::InvalidRow, 3);
        check(valid + "1,1,,,,,", Error::InvalidValue, 3);
        check(valid + "1,12,181,,,,", Error::InvalidValue, 3);
        check(valid + "1,,,NaN,,,", Error::InvalidValue, 3);
        check(valid + "1,,,12ft,,,", Error::InvalidNumber, 3);
        check(valid + std::string(1025, 'x'), Error::Capacity, 3);
        check(std::string(maximumRecordingBytes + 1, 'x'), Error::Capacity, 0);
    }

    void rowAndTimeLimits()
    {
        std::string bytes = header;
        bytes.reserve(1'400'000);
        for (int i = 0; i < 100'000; ++i) {
            bytes += std::to_string(i) + ",,,,,,\n";
        }
        auto full = recording(bytes);
        const auto last = full.readAt(99999ms);
        QCOMPARE(std::get<Observation>(last).sample.sequence, 99999U);
        auto excess = recording(bytes + "100000,,,,,,");
        QCOMPARE(std::get<Failure>(excess.readAt(0ms)).code, Error::Capacity);
        auto hour = recording(std::string(header) + "0,,,,,,\n3600000,,,,,,");
        QVERIFY(std::get<Observation>(hour.readAt(1h)).sample.time == 1h);
    }

    void replacementReaderMustReturnAnOrderedTimeline()
    {
        Recording invalid([](const std::stop_token&) {
            return RecordingRows{validate(0, 0ms, {}), validate(1, 2s, {}), validate(2, 1s, {})};
        });
        QCOMPARE(std::get<Failure>(invalid.readAt(0ms)).code, Error::InvalidResponse);

        int reads = 0;
        Recording valid([&reads](const std::stop_token&) {
            ++reads;
            return RecordingRows{validate(0, 0ms, {}), validate(1, 2s, {})};
        });
        QVERIFY(std::get<Observation>(valid.readAt(2s)).sample.time == 2s);
        QVERIFY(std::get<Observation>(valid.readAt(1s)).sample.time == 0ms);
        QCOMPARE(reads, 1);
    }

    void cancellationBeforeRead()
    {
        std::stop_source cancellation;
        cancellation.request_stop();
        auto source = recording("bad header");
        QCOMPARE(std::get<Failure>(source.readAt(0ms, cancellation.get_token())).code,
                 Error::Cancelled);
    }
};

QTEST_APPLESS_MAIN(SourceTest)
#include "SourceTest.moc"
