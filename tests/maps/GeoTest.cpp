#include "../../src/services/maps/CacheGuard.h"
#include <QtTest/QTest>
#include <gcs/contracts/MapPerformance.h>
#include <gcs/domain/GeoMath.h>
#include <limits>

using namespace gcs;

class GeoTest final : public QObject
{
    Q_OBJECT
private slots:
    void nearestWorldCopy()
    {
        QVERIFY(std::abs(geo::nearestLongitude(-179.9, 179.8) - 180.1) < 1e-9);
        QVERIFY(std::abs(geo::nearestLongitude(179.9, -179.8) + 180.1) < 1e-9);
        QCOMPARE(geo::nearestLongitude(-180., 180.), 180.);
        QCOMPARE(geo::nearestLongitude(0., 360.), 360.);
    }

    void latitudeDomain()
    {
        QVERIFY(geo::mercatorContains(0));
        QVERIFY(geo::mercatorContains(geo::mercatorLatitude));
        QVERIFY(geo::mercatorContains(-geo::mercatorLatitude));
        QVERIFY(!geo::mercatorContains(std::nextafter(geo::mercatorLatitude, 90.)));
        QVERIFY(!geo::mercatorContains(-90.));
        QVERIFY(!geo::mercatorContains(std::numeric_limits<double>::quiet_NaN()));
    }

    void cacheSpace()
    {
        constexpr qint64 reserve = video::freeFloor + video::closeReserve + video::writeWindow;
        QVERIFY(!cacheHasSpace(-1, true));
        QVERIFY(!cacheHasSpace(reserve + mapVolumeLimit - 1, false));
        QVERIFY(cacheHasSpace(reserve + mapVolumeLimit, false));
        QVERIFY(!cacheHasSpace(reserve + mapVolumeLimit / 2 - 1, true));
        QVERIFY(cacheHasSpace(reserve + mapVolumeLimit / 2, true));
        QCOMPARE(maps::budget(0).cacheMiB * video::MiB, mapCacheLimit / 2);
        QCOMPARE(maps::budget(1).cacheMiB * video::MiB, mapCacheLimit);
        QCOMPARE(maps::budget(2).cacheMiB * video::MiB, mapCacheLimit);
    }
};

QTEST_GUILESS_MAIN(GeoTest)
#include "GeoTest.moc"
