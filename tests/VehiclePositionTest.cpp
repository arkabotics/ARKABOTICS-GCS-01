#include <QDateTime>
#include <QtTest/QTest>
#include <gcs/PositionBridge.h>
#include <gcs/presentation/HistoryModel.h>

using namespace gcs;
using namespace gcs::flight;
using namespace std::chrono_literals;

namespace
{
const QByteArray packet = R"({"version":1,"source":"LIVE","vehicle":7,"boot":3,"seq":42,
"utc_ms":100000,"fix":2,"lat_e7":-121234567,"lon_e7":770000001,"msl_mm":12500,
"home_mm":-2350,"heading_cdeg":9123,"course_cdeg":27000,"speed_cms":395,"hacc_mm":250})";
constexpr MonotonicTime now{10s};
constexpr UtcTime utc{100s};
} // namespace

class VehiclePositionTest final : public QObject
{
    Q_OBJECT
private slots:
    void scaling()
    {
        const auto f = decodePosition(packet);
        QVERIFY(f);
        VehicleStateStore store(AircraftId{7});
        QCOMPARE(store.accept(*f, now, utc), Issue::None);
        const auto view = store.snapshot(now);
        QCOMPARE(view.source, SourceKind::Live);
        QCOMPARE(view.sourceTime, utc);
        QCOMPARE(view.received, now);
        QCOMPARE(view.fix, Fix::ThreeD);
        QVERIFY(view.current && view.current->position.value());
        const auto& sample = *view.current;
        QCOMPARE(sample.position.value()->latitudeDeg, -12.1234567);
        QCOMPARE(sample.position.value()->longitudeDeg, 77.0000001);
        QCOMPARE(*sample.altitudeMslM.value(), 12.5);
        QCOMPARE(*view.relativeHomeM, -2.35);
        QCOMPARE(*sample.speedMps.value(), 3.95);
        QCOMPARE(*sample.headingDeg.value(), 91.23);
        QCOMPARE(*view.courseDeg, 270.);
        QCOMPARE(*view.horizontalUncertaintyM, .25);
        QVERIFY(!decodePosition(QByteArray(packet).replace("LIVE", "SIMULATION")));
        QVERIFY(!decodePosition(QByteArray(packet).replace("LIVE", "REPLAY")));
        QVERIFY(!decodePosition(QByteArray(packet).replace("9123", "91.23")));
        QVERIFY(!decodePosition(QByteArray(packet).replace("9123", "false")));
        QVERIFY(!decodePosition(packet + QByteArray(1024, ' ')));
        auto unknown = decodePosition(QByteArray(packet).replace("9123", "null"));
        QVERIFY(unknown && !unknown->fields.headingDeg);
    }

    void validation()
    {
        auto f = decodePosition(packet).value();
        VehicleStateStore store(f.aircraft);
        QCOMPARE(store.snapshot(now).validity, PositionState::NoData);
        f.fields.latitudeDeg = 0;
        f.fields.longitudeDeg = 0;
        f.fix = Fix::None;
        QCOMPARE(store.accept(f, now, utc), Issue::None);
        auto view = store.snapshot(now);
        QCOMPARE(view.validity, PositionState::Degraded);
        QVERIFY(!view.current->position.value() && !view.lastKnown);
        f.fix = Fix::TwoD;
        ++f.sequence;
        f.sourceTime += 1ms;
        QCOMPARE(store.accept(f, now + 1ms, utc + 1ms), Issue::None);
        view = store.snapshot(now + 1ms);
        QCOMPARE(view.validity, PositionState::Degraded);
        QVERIFY(view.current->position.value());
        f.fix = Fix::ThreeD;
        f.fields.longitudeDeg = 180.0000001;
        f.fields.headingDeg = 360;
        f.courseDeg = -1;
        f.horizontalUncertaintyM = -2;
        ++f.sequence;
        f.sourceTime += 1ms;
        QCOMPARE(store.accept(f, now + 2ms, utc + 2ms), Issue::InvalidMeasurement);
        view = store.snapshot(now + 2ms);
        QCOMPARE(view.validity, PositionState::Degraded);
        QVERIFY(!view.current->position.value() && !view.current->headingDeg.value());
        QVERIFY(!view.courseDeg && !view.horizontalUncertaintyM);
        QCOMPARE(view.lastKnown->longitudeDeg, 0.);
    }

    void orderingAndRecovery()
    {
        auto f = decodePosition(packet).value();
        VehicleStateStore store(f.aircraft);
        QCOMPARE(store.accept(f, now, utc + 501ms), Issue::InvalidTime);
        QCOMPARE(store.accept(f, now, utc - 1ms), Issue::InvalidTime);
        QCOMPARE(store.accept(f, now, utc + 100ms), Issue::None);
        QCOMPARE(store.snapshot(now + 400ms).validity, PositionState::Valid);
        QCOMPARE(store.accept(f, now + 400ms, utc + 500ms), Issue::Duplicate);
        auto stale = store.snapshot(now + 401ms);
        QVERIFY(!stale.current && stale.lastKnown);
        QCOMPARE(stale.validity, PositionState::Stale);
        QCOMPARE(stale.communication, Connection::Available);
        ++f.sequence;
        QCOMPARE(store.accept(f, now + 400ms, utc + 500ms), Issue::OutOfOrder);
        f.sourceTime += 3s;
        f.aircraft = AircraftId{8};
        QCOMPARE(store.accept(f, now + 3s, utc + 3s), Issue::InvalidBinding);
        auto lost = store.snapshot(now + 3s);
        QCOMPARE(lost.validity, PositionState::Lost);
        QCOMPARE(lost.communication, Connection::Interrupted);
        f.aircraft = AircraftId{7};
        QCOMPARE(store.accept(f, now + 3s, utc + 3s), Issue::None);
        auto restored = store.snapshot(now + 3s);
        QCOMPARE(restored.validity, PositionState::Valid);
        QVERIFY(restored.binding.session > lost.binding.session);
        f.sequence = 1;
        f.sourceTime += 100ms;
        QCOMPARE(store.accept(f, now + 3100ms, utc + 3100ms), Issue::OutOfOrder);
        ++f.boot;
        f.fix = Fix::None;
        QCOMPARE(store.accept(f, now + 3100ms, utc + 3100ms), Issue::None);
        auto reboot = store.snapshot(now + 3100ms);
        QVERIFY(reboot.binding.session > restored.binding.session);
        QVERIFY(!reboot.lastKnown && !reboot.current->position.value());
        --f.boot;
        f.sequence = 999;
        f.sourceTime += 1ms;
        QCOMPARE(store.accept(f, now + 3101ms, utc + 3101ms), Issue::OutOfOrder);
    }

    void localSocketToDisplay()
    {
        PositionBridge bridge(AircraftId{7});
        QVERIFY(bridge.listen(0));
        auto& model = bridge.model();
        HistoryModel map;
        map.setSession(&model);
        QCOMPARE(model.positionState(), QStringLiteral("NO DATA"));
        QVERIFY(!map.geoMarker().isValid());
        QUdpSocket sender;
        auto send = [&](int seq) {
            auto bytes = QByteArray(packet).replace(
                "100000", QByteArray::number(QDateTime::currentMSecsSinceEpoch()));
            bytes.replace(":42,", ":" + QByteArray::number(seq) + ",");
            QCOMPARE(sender.writeDatagram(bytes, QHostAddress::LocalHost, bridge.port()),
                     bytes.size());
        };
        send(42);
        QVERIFY(QTest::qWaitFor([&] { return model.positionState() == QStringLiteral("VALID"); }));
        QCOMPARE(map.geoMarker().toPointF(), QPointF(77.0000001, -12.1234567));
        QCOMPARE(model.heading(), QStringLiteral("091"));
        QCOMPARE(model.altitude(), QStringLiteral("12.5"));
        QCOMPARE(model.status()["kind"].toString(), QStringLiteral("live"));
        send(43);
        QVERIFY(QTest::qWaitFor([&] { return !map.geoPaths().isEmpty(); }));
        QVERIFY(QTest::qWaitFor([&] { return model.positionState() == QStringLiteral("STALE"); }));
        QVERIFY(!map.geoMarker().isValid() && model.heading().isEmpty());
        QVERIFY(map.coordinate().contains("Last known"));
        QVERIFY(QTest::qWaitFor([&] { return model.positionState() == QStringLiteral("LOST"); }));
        send(44);
        QVERIFY(QTest::qWaitFor([&] { return model.positionState() == QStringLiteral("VALID"); }));
        QVERIFY(map.geoMarker().isValid() && map.geoPaths().isEmpty());
    }
};
QTEST_GUILESS_MAIN(VehiclePositionTest)
#include "VehiclePositionTest.moc"
