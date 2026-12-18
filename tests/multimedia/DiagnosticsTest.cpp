#include <QtCore/QFile>
#include <QtCore/QJsonDocument>
#include <QtCore/QTemporaryDir>
#include <QtTest/QTest>
#include <gcs/diagnostics/Report.h>

using namespace std::chrono_literals;
using namespace gcs;
using namespace gcs::diag;

class DiagnosticsTest final : public QObject
{
    Q_OBJECT
private slots:
    void nearestRankAndAge()
    {
        const Time start{};
        Window data;
        data.add(start + 1ms, start);
        QCOMPARE(data.summarize(start).count, 0U);
        for (int i = 100; i > 0; --i)
            data.add(start - std::chrono::milliseconds(i), start);
        const auto stats = data.summarize(start + 59s);
        QCOMPARE(stats.count, 100U);
        QCOMPARE(stats.p50, 50.);
        QCOMPARE(stats.p95, 95.);
        QCOMPARE(stats.p99, 99.);
        QCOMPARE(data.summarize(start + 60s).count, 0U);
        data.add(start + 60s, start + 60s);
        QCOMPARE(data.summarize(start + 60s).count, 1U);
        QCOMPARE(data.summarize(start + 60s).p99, 0.);
    }

    void ringWrapAndResets()
    {
        Window data;
        const Time start{};
        for (std::size_t i = 0; i < Window::capacity; ++i)
            data.add(start, start + 9ms);
        for (std::size_t i = 0; i < Window::capacity; ++i)
            data.add(start, start + 3ms);
        const auto stats = data.summarize(start + 1s);
        QCOMPARE(stats.count, Window::capacity);
        QCOMPARE(stats.p99, 3.);
        QVERIFY(!rate(5, 3, 1s));
        QVERIFY(!rate(0, 3, 0ms));
        QVERIFY(!rate({}, 1, 1s));
        QVERIFY(!rate(3, {}, 1s));
        QCOMPARE(*rate(5, 5, 1s), 0.);
        QCOMPARE(*rate(1, 10, 1500ms), 6.);
    }

    void swapsExcludeOverlaysAndInFlightWork()
    {
        const Time start{};
        RenderSampler sampler(12);
        sampler.swap(start, 12);
        sampler.press(start + 5ms);
        sampler.press(start + 6ms);
        sampler.swap(start + 16ms, 13);
        sampler.synchronize();
        sampler.swap(start + 32ms, 13);
        sampler.swap(start + 48ms, 16);
        const auto stats = sampler.snapshot();
        QCOMPARE(stats.swaps, 4U);
        QCOMPARE(stats.videoSwaps, 2U);
        QCOMPARE(stats.coalesced, 1U);
        QCOMPARE(stats.intervals.summarize(start + 1s).p95, 16.);
        QCOMPARE(stats.responses.summarize(start + 1s).count, 1U);
        QCOMPARE(stats.responses.summarize(start + 1s).p50, 27.);
    }

    void ratesAndUnavailable()
    {
        const Time start{};
        Report report(start);
        Resources host;
        host.cpuNs = 0;
        host.writeBytes = 400;
        video::Snapshot source;
        source.id = 1;
        RenderStats frames;
        const auto take = [&] {
            report.sample(host.at, host, source, {}, {}, frames, true, "Test pattern");
            return report.samples().last().toObject();
        };
        const auto first = take();
        QVERIFY(first["presentedFpsEstimate"].isNull());
        QVERIFY(first["cpuCorePercent"].isNull());
        QVERIFY(first["gpuDevicePercent"].isNull());
        QVERIFY(first["swapIntervalMs"].toObject()["p50"].isNull());
        host.at += 2s;
        host.cpuNs = 3000000000U;
        host.writeBytes = 2400;
        frames.videoSwaps = 58;
        source.received = 60;
        source.replaced = 2;
        const auto second = take();
        QCOMPARE(second["receivedFps"].toDouble(), 30.);
        QCOMPARE(second["presentedFpsEstimate"].toDouble(), 29.);
        QCOMPARE(second["previewReplaced"].toInt(), 2);
        QCOMPARE(second["cpuCorePercent"].toDouble(), 150.);
        QCOMPARE(second["processWriteBytesPerSec"].toDouble(), 1000.);
        ++frames.missed;
        host.at += 1s;
        QVERIFY(take()["presentedFpsEstimate"].isNull());
        ++source.id;
        host.at += 1s;
        const auto switched = take();
        QVERIFY(switched["receivedFps"].isNull());
        QVERIFY(switched["presentedFpsEstimate"].isNull());
    }

    void boundedReportAndIo()
    {
        const Time start{};
        Report report(start);
        for (int i = 0; i < 100; ++i) {
            const auto at = start + std::chrono::seconds(i);
            report.event(at, 1, "Source", "failed", "decode");
            report.sample(at, {}, {}, {}, {}, {}, false, "Camera");
        }
        const auto doc = report.document({});
        QCOMPARE(report.events().size(), Report::maxEvents);
        QCOMPARE(report.samples().size(), Report::maxPoints);
        QCOMPARE(doc["expiredSamples"].toInt(), 40);
        QCOMPARE(doc["expiredEvents"].toInt(), 36);
        QCOMPARE(report.samples().first().toObject()["atMs"].toInt(), 40000);
        QCOMPARE(report.events().last().toObject()["atMs"].toInt(), 99000);
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QVERIFY(!writeReport("", doc).error.isEmpty());
        const auto saved = writeReport(dir.path(), doc);
        QVERIFY(saved.error.isEmpty());
        QFile file(saved.path);
        QVERIFY(file.open(QIODevice::ReadOnly));
        const auto bytes = file.readAll();
        QVERIFY(bytes.size() < 256 * 1024);
        QCOMPARE(QJsonDocument::fromJson(bytes).object(), doc);
        QVERIFY(!writeReport(saved.path, doc).error.isEmpty());
        const auto next = writeReport(dir.path(), doc);
        QVERIFY(next.error.isEmpty());
        QVERIFY(next.path != saved.path);
    }
};
QTEST_GUILESS_MAIN(DiagnosticsTest)
#include "DiagnosticsTest.moc"
