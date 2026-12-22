#include <gcs/media/GStreamer.h>
#include <gcs/media/Session.h>
#include <gcs/media/Surface.h>

#include <QtCore/QFile>
#include <QtCore/QSemaphore>
#include <QtCore/QTemporaryDir>
#include <QtQuick/QQuickWindow>
#include <QtTest/QSignalSpy>
#include <QtTest/QTest>

#include <atomic>
#include <condition_variable>
#include <mutex>

using namespace gcs::video;

namespace
{
class Burst final : public Backend
{
public:
    Capabilities inspect() const override
    {
        return {};
    }
    Result run(const Source&, const Submit& submit, std::stop_token token,
               const LossHandler&) const override
    {
        for (int i = 0; i < 64; ++i) {
            QImage image(4, 4, QImage::Format_RGB32);
            image.fill(qRgb(i, 0, 0));
            Observation frame{};
            frame.arrival = Clock::now();
            submit(frame, std::move(image));
        }
        offered.release();
        std::mutex lock;
        std::unique_lock held(lock);
        std::condition_variable_any wake;
        wake.wait(held, token, [] { return false; });
        exited.release();
        return {};
    }
    mutable QSemaphore offered;
    mutable QSemaphore exited;
};

// Keeps the first worker alive across cancellation and emits a late sample
// before retiring. A generation may only begin after run has returned.
class Delayed final : public Backend
{
public:
    Capabilities inspect() const override
    {
        return {};
    }
    Result run(const Source&, const Submit& send, std::stop_token stop,
               const LossHandler&) const override
    {
        if (++owners > 1)
            overlap = true;
        const auto n = ++calls;
        if (n == 1) {
            std::mutex mutex;
            std::unique_lock lock(mutex);
            std::condition_variable_any cv;
            cv.wait(lock, stop, [] { return false; });
            Observation frame{};
            frame.arrival = Clock::now();
            send(frame, QImage(2, 2, QImage::Format_RGB32));
        }
        --owners;
        return stop.stop_requested() ? Result{} : Result{{Error::SourceUnavailable, Stage::Input}};
    }
    mutable std::atomic_int calls{}, owners{};
    mutable std::atomic_bool overlap{};
};

void waitForEnd(Session& session)
{
    QVERIFY(QTest::qWaitFor([&] { return !session.active(); }, 8000));
    QVERIFY(!session.state().cleanupFailed && !session.state().overdue);
}
} // namespace

class VideoTest final : public QObject
{
    Q_OBJECT
private slots:
    void networkCancellationAndReplacement()
    {
        auto backend = std::make_shared<Delayed>();
        unsigned pictures{};
        Session session(backend, [&](const QImage& image) { pictures += !image.isNull(); });
        QVERIFY(session.select(Network{"rtsp://first"}));
        QVERIFY(QTest::qWaitFor([&] { return backend->calls == 1; }));
        QVERIFY(session.select(Network{"rtsp://second", 200, 1}));
        QVERIFY(!session.select(TestPattern{}));
        waitForEnd(session);
        QCOMPARE(backend->calls.load(), 3);
        QCOMPARE(session.state().id, 3U);
        QCOMPARE(session.state().phase, Phase::Unavailable);
        QCOMPARE(pictures, 0U);
        QVERIFY(!backend->overlap);
        QCOMPARE(backend->owners.load(), 0);

        QVERIFY(session.select(Network{"rtsp://cancel"}));
        QVERIFY(QTest::qWaitFor([&] { return session.state().phase == Phase::Unavailable; }));
        QVERIFY(session.active());
        session.stop();
        QTest::qWait(600);
        QCOMPARE(backend->calls.load(), 4);
        QVERIFY(!session.active());
        QCOMPARE(session.state().phase, Phase::Idle);

        auto silent = std::make_shared<Delayed>();
        Session closing(silent, {});
        QVERIFY(closing.select(Network{"rtsp://silent"}));
        QVERIFY(QTest::qWaitFor([&] { return silent->calls == 1; }));
        closing.stop();
        waitForEnd(closing);
        QCOMPARE(closing.state().phase, Phase::Idle);
        QCOMPARE(closing.state().received, 1U);
        QCOMPARE(closing.state().delivered, 0U);
    }

    void latestFrameAndOwnership()
    {
        auto producer = std::make_shared<Burst>();
        int red = -1;
        auto* gui = QThread::currentThread();
        {
            Session session(producer, [&](const QImage& image) {
                QCOMPARE(QThread::currentThread(), gui);
                if (!image.isNull())
                    red = image.pixelColor(0, 0).red();
            });
            QVERIFY(session.select(TestPattern{}));
            // Test-only consumer stall. All 64 submissions precede GUI dispatch.
            QVERIFY(producer->offered.tryAcquire(1, 2000));
            QVERIFY(QTest::qWaitFor([&] { return red == 63; }));
            QCOMPARE(session.state().replaced, 63U);
            QCOMPARE(session.state().delivered, 1U);
            session.stop();
            session.stop();
            waitForEnd(session);
            QCOMPARE(session.state().phase, Phase::Idle);
            QVERIFY(producer->exited.tryAcquire());
            QVERIFY(session.select(TestPattern{}));
            QVERIFY(producer->offered.tryAcquire(1, 2000));
        }
        // Owner destruction cancels the task even with a pending GUI notification.
        QVERIFY(producer->exited.tryAcquire(1, 2000));
        QCoreApplication::processEvents();
    }

    void files_data()
    {
        QTest::addColumn<QString>("path");
        QTest::addColumn<int>("frames");
        QTest::addColumn<int>("width");
        QTest::addColumn<QString>("decoder");
        QTest::newRow("vp8") << QStringLiteral("fixture.webm") << 24 << 320
                             << QStringLiteral("vp8dec");
        QTest::newRow("h264") << QStringLiteral("fixture.mp4") << 30 << 640
                              << QStringLiteral("openh264dec");
    }

    void files()
    {
        QFETCH(QString, path);
        QFETCH(int, frames);
        QFETCH(int, width);
        QFETCH(QString, decoder);
        const auto backend = makeGStreamer();
        const auto caps = backend->inspect();
        QVERIFY(caps.initialized && caps.pattern && caps.webmVp8);
        QImage retained;
        Session session(backend, [&](const QImage& image) {
            if (!image.isNull() && retained.isNull())
                retained = image;
        });
        QVERIFY(session.select(Clip{path.toStdString()}));
        waitForEnd(session);
        if (decoder == "openh264dec" && !caps.mp4H264) {
            QCOMPARE(session.state().failure.code, Error::MissingPlugin);
            return;
        }
        const auto& state = session.state();
        QCOMPARE(state.phase, Phase::Ended);
        QCOMPARE(state.received, static_cast<std::uint64_t>(frames));
        QCOMPARE(state.delivered + state.replaced, state.received);
        QVERIFY(state.delivered > 0);
        QVERIFY(state.latest && state.latest->pts);
        QCOMPARE(state.latest->format.width, width);
        QCOMPARE(state.latest->format.rateNumerator, frames);
        QCOMPARE(QString::fromStdString(state.latest->format.decoder), decoder);
        // The retained read-only lease is valid beyond graph teardown.
        QCOMPARE(retained.width(), width);
        QVERIFY(retained.pixelColor(20, 20) != retained.pixelColor(width - 20, 20));
    }

    void truncatedContainers()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        Session session(makeGStreamer(), [](const QImage&) {});
        for (const auto* path : {"fixture.webm", "fixture.mp4"}) {
            QFile source(path);
            QVERIFY(source.open(QIODevice::ReadOnly));
            const auto bytes = source.readAll();
            for (int percent : {1, 50, 90, 99}) {
                QFile cut(dir.filePath(path));
                QVERIFY(cut.open(QIODevice::WriteOnly));
                const auto size = bytes.size() * percent / 100;
                QCOMPARE(cut.write(bytes.constData(), size), size);
                cut.close();
                QVERIFY(session.select(Clip{cut.fileName().toStdString()}));
                waitForEnd(session);
                QVERIFY(session.state().failure.code != Error::None);
                QCOMPARE(session.state().received, 0U);
            }
        }
    }

    void prematureEos()
    {
        // Keep the byte extent intact but declare twice the video timeline in
        // the fixture's EBML Duration (float64, in milliseconds).
        QTemporaryDir dir;
        QFile source("fixture.webm");
        QVERIFY(source.open(QIODevice::ReadOnly));
        auto bytes = source.readAll();
        const auto duration = QByteArray::fromHex("448988408f400000000000");
        const auto pos = bytes.indexOf(duration);
        QVERIFY(pos >= 0);
        bytes.replace(pos, duration.size(), QByteArray::fromHex("448988409f400000000000"));
        QFile bad(dir.filePath("early.webm"));
        QVERIFY(bad.open(QIODevice::WriteOnly));
        QCOMPARE(bad.write(bytes), bytes.size());
        bad.close();
        Session session(makeGStreamer(), {}, {localOutput, webmWriter});
        QSignalSpy saved(&session.recorder(), &Recorder::published);
        QVERIFY(session.select(Clip{bad.fileName().toStdString()}));
        QVERIFY(QTest::qWaitFor([&] { return session.state().phase == Phase::Running; }));
        QVERIFY(session.startRecording({dir.path().toStdString(), Profile::WebmVp8}));
        waitForEnd(session);
        QCOMPARE(session.state().phase, Phase::Interrupted);
        QCOMPARE(session.recordingState().phase, CapturePhase::Incomplete);
        QCOMPARE(saved.size(), 0);
    }

    void faultsAndRecovery()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        Session session(makeGStreamer(), [](const QImage&) {});
        QVERIFY(!session.select(Clip{"https://invalid"}));
        QVERIFY(!session.active());
        QFile file(dir.filePath("bad.webm"));
        const Clip clip{file.fileName().toStdString()};
        QVERIFY(session.select(clip));
        waitForEnd(session);
        QCOMPARE(session.state().phase, Phase::Unavailable);
        QCOMPARE(session.state().failure.code, Error::SourceUnavailable);
        QVERIFY(file.open(QIODevice::WriteOnly));
        QCOMPARE(file.write("#EXTM3U\nother.mp4\n"), 18);
        file.close();
        QVERIFY(session.select(clip));
        waitForEnd(session);
        QCOMPARE(session.state().failure.code, Error::UnsupportedFormat);
        QVERIFY(file.open(QIODevice::WriteOnly));
        QVERIFY(file.write(QByteArray::fromHex("1a45dfa3") + QByteArray(64, 'x')) > 0);
        file.close();
        QVERIFY(session.select(clip));
        waitForEnd(session);
        QCOMPARE(session.state().phase, Phase::Failed);
        QVERIFY(session.select(TestPattern{4}));
        waitForEnd(session);
        QCOMPARE(session.state().phase, Phase::Interrupted);
        QCOMPARE(session.state().failure.code, Error::Interrupted);
        QCOMPARE(session.state().received, 4U);
        QVERIFY(session.select(Clip{"fixture.webm"}));
        waitForEnd(session);
        QCOMPARE(session.state().phase, Phase::Ended);
        QCOMPARE(session.state().failure.code, Error::None);
    }

    void switchAndStop()
    {
        Session session(makeGStreamer(), [](const QImage&) {});
        for (int cycle = 0; cycle < 10; ++cycle) {
            QVERIFY(session.select(TestPattern{}));
            QVERIFY(QTest::qWaitFor([&] { return session.state().phase == Phase::Running; }));
            const auto id = session.state().id;
            QVERIFY(session.select(Clip{"fixture.webm"}));
            QCOMPARE(session.state().phase, Phase::Stopping);
            QVERIFY(!session.select(TestPattern{}));
            QVERIFY(QTest::qWaitFor([&] {
                return session.state().id == id + 1 && session.state().phase == Phase::Running;
            }));
            QCOMPARE(session.state().latest->format.width, 320);
            session.stop();
            waitForEnd(session);
            QCOMPARE(session.state().phase, Phase::Idle);
        }
        QVERIFY(session.select(TestPattern{}));
        QVERIFY(session.select(Clip{"fixture.webm"}));
        const auto id = session.state().id;
        session.stop();
        waitForEnd(session);
        QCOMPARE(session.state().id, id);
        QCOMPARE(session.state().phase, Phase::Idle);
    }

    void presentation()
    {
        QQuickWindow window;
        window.setColor(Qt::black);
        window.resize(800, 600);
        auto* surface = new Surface(window.contentItem());
        surface->setSize(window.size());
        Session session(makeGStreamer(),
                        [surface](QImage image) { surface->submit(std::move(image)); });
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        QVERIFY(session.select(TestPattern{}));
        QVERIFY(QTest::qWaitFor([&] { return surface->textureCount() >= 3; }));
        const auto shot = window.grabWindow();
        QVERIFY(!shot.isNull());
        QCOMPARE(shot.pixelColor(100, 20), QColor(Qt::black));
        QVERIFY(shot.pixelColor(50, 150).lightness() > 180);
        QVERIFY(shot.pixelColor(50, 150) != shot.pixelColor(500, 150));
        const auto path = qEnvironmentVariable("GCS_VIDEO_CAPTURE");
        if (!path.isEmpty())
            QVERIFY(shot.save(path));
        session.outputFailed();
        waitForEnd(session);
        QCOMPARE(session.state().failure.code, Error::OutputUnavailable);
        QVERIFY(QTest::qWaitFor(
            [&] { return window.grabWindow().pixelColor(50, 150) == QColor(Qt::black); }));
    }
};
QTEST_MAIN(VideoTest)
#include "VideoTest.moc"
