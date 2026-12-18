#include <gcs/application/media/CapturePolicy.h>
#include <gcs/media/GStreamer.h>
#include <gcs/media/Session.h>

#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QTemporaryDir>
#include <QtTest/QSignalSpy>
#include <QtTest/QTest>

#include <atomic>
#include <thread>
#include <unistd.h>

using namespace gcs::video;
using namespace std::chrono_literals;

namespace
{
enum class Fault : std::uint8_t { Slow, Exhausted, Write, Seal, Truncate, Publish };

// Inject faults at the storage boundary while exercising the real codec and validator.
class FaultOutput final : public Output
{
public:
    FaultOutput(Fault fault, std::shared_ptr<std::atomic_bool> blocked)
        : fault_(fault), blocked_(std::move(blocked))
    {
    }

    CaptureError prepare(const Destination& destination, const std::string& id) override
    {
        path_ = QString::fromStdString(destination.directory + "/" + id + ".partial");
        return disk_->prepare(destination, id);
    }
    int descriptor() const override
    {
        return disk_->descriptor();
    }
    CaptureError grant(std::uint64_t bytes) override
    {
        if (fault_ == Fault::Slow && !delayed_) {
            delayed_ = true;
            *blocked_ = true;
            std::this_thread::sleep_for(1000ms);
            *blocked_ = false;
        }
        if (fault_ == Fault::Exhausted)
            return CaptureError::Space;
        if (fault_ == Fault::Write)
            return CaptureError::Write;
        return disk_->grant(bytes);
    }
    bool warning() const override
    {
        return disk_->warning();
    }
    CaptureError seal(std::uint64_t& bytes) override
    {
        if (fault_ == Fault::Seal)
            return CaptureError::Finalization;
        if (fault_ == Fault::Truncate && !QFile::resize(path_, 32))
            return CaptureError::Write;
        return disk_->seal(bytes);
    }
    CaptureError publish() override
    {
        if (fault_ == Fault::Publish)
            return CaptureError::Publication;
        return disk_->publish();
    }
    bool abandon() override
    {
        return disk_->abandon();
    }

private:
    std::unique_ptr<Output> disk_ = localOutput();
    const Fault fault_;
    std::shared_ptr<std::atomic_bool> blocked_;
    bool delayed_{};
    QString path_;
};

Destination destination(const QTemporaryDir& dir)
{
    return {dir.path().toStdString(), Profile::WebmVp8};
}

RecordingPorts ports()
{
    return {localOutput, webmWriter};
}
} // namespace

class RecordingTest final : public QObject
{
    Q_OBJECT
private slots:
    void repeatedAndNavigation()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        int displays = 0;
        auto display = [&](const QImage& image) {
            if (!image.isNull())
                ++displays;
        };
        Session session(makeGStreamer(), display, ports());
        RecordingControl& control = session;
        QSignalSpy library(&session.recorder(), &Recorder::published);
        const auto& capture = control.recordingState();
        QVERIFY(!control.startRecording(destination(dir)));
        QCOMPARE(capture.error, CaptureError::NoSource);
        QVERIFY(session.select(TestPattern{}));
        QVERIFY(QTest::qWaitFor([&] { return displays > 0; }));
        std::string last;
        for (int i = 1; i <= 3; ++i) {
            QVERIFY(control.startRecording(destination(dir)));
            QVERIFY(!control.startRecording(destination(dir)));
            QVERIFY(!session.select(TestPattern{}));
            QVERIFY(QTest::qWaitFor([&] { return capture.phase == CapturePhase::Active; }));
            const auto before = capture.artifact.frames;
            const auto displayed = displays;
            if (i == 2) {
                session.outputFailed();
                QVERIFY(session.displayFailed());
            } else
                session.setDisplay({});
            QVERIFY(QTest::qWaitFor([&] { return capture.artifact.frames >= before + 5; }));
            QCOMPARE(displays, displayed);
            session.setDisplay(display);
            QVERIFY(QTest::qWaitFor([&] { return displays > displayed; }));
            control.stopRecording();
            control.stopRecording();
            QVERIFY(QTest::qWaitFor([&] { return !control.recordingBusy(); }));
            if (capture.phase != CapturePhase::Saved) {
                qInfo("Attempt %d phase=%s error=%s frames=%llu peak_queue_bytes=%llu", i,
                      name(capture.phase), name(capture.error),
                      static_cast<unsigned long long>(capture.artifact.frames),
                      static_cast<unsigned long long>(capture.peakQueueBytes));
            }
            QCOMPARE(capture.phase, CapturePhase::Saved);
            QCOMPARE(library.size(), i);
            const auto file = qvariant_cast<Artifact>(library.last().first());
            QVERIFY(!file.id.empty() && !file.createdUtc.empty());
            QVERIFY(file.id != last);
            last = file.id;
            QCOMPARE(file.sessionId, session.state().id);
            QCOMPARE(file.frames, capture.artifact.frames);
            QVERIFY(file.duration > 0ns);
            QVERIFY(capture.peakQueueBytes > 0 && capture.peakQueueBytes <= queueBytes);
            QCOMPARE(session.state().phase, Phase::Running);
            const auto path = dir.filePath(QString::fromStdString(file.id) + ".webm");
            QCOMPARE(QFileInfo(path).size(), static_cast<qint64>(file.bytes));
            Session playback(makeGStreamer(), {});
            QVERIFY(playback.select(Clip{path.toStdString()}));
            QVERIFY(QTest::qWaitFor([&] { return !playback.active(); }));
            QCOMPARE(playback.state().phase, Phase::Ended);
            QCOMPARE(playback.state().received, file.frames);
        }
        session.stop();
        QVERIFY(QTest::qWaitFor([&] { return !session.active(); }));
        QCOMPARE(QDir(dir.path()).entryList(QDir::Files).size(), 3);
    }

    void shutdownAndInterruption_data()
    {
        QTest::addColumn<bool>("interrupted");
        QTest::newRow("graceful-application-stop") << false;
        QTest::newRow("live-eos") << true;
    }

    void shutdownAndInterruption()
    {
        QFETCH(bool, interrupted);
        QTemporaryDir dir;
        Session session(makeGStreamer(), {}, ports());
        QSignalSpy library(&session.recorder(), &Recorder::published);
        QSignalSpy closed(&session, &Session::settled);
        QVERIFY(session.select(TestPattern{interrupted ? 30 : 0}));
        QVERIFY(QTest::qWaitFor([&] { return session.state().phase == Phase::Running; }));
        QVERIFY(session.startRecording(destination(dir)));
        const auto& capture = session.recordingState();
        QVERIFY(QTest::qWaitFor([&] { return capture.phase == CapturePhase::Active; }));
        if (!interrupted)
            session.stop();
        QVERIFY(QTest::qWaitFor([&] { return closed.size() == 1; }));
        QVERIFY(!session.active());
        QCOMPARE(library.size(), interrupted ? 0 : 1);
        QCOMPARE(capture.phase, interrupted ? CapturePhase::Incomplete : CapturePhase::Saved);
        QCOMPARE(capture.error, interrupted ? CaptureError::SourceLost : CaptureError::None);
        QCOMPARE(session.state().phase, interrupted ? Phase::Interrupted : Phase::Idle);
        QCOMPARE(QDir(dir.path()).entryList({"*.webm"}, QDir::Files).size(), library.size());
    }

    void lockedDirectoryAndCollision()
    {
        QTemporaryDir dir;
        const std::string id = "00000000-0000-0000-0000-000000000000";
        const auto request = destination(dir);
        auto output = localOutput();
        QCOMPARE(output->prepare(request, id), CaptureError::None);
        QCOMPARE(localOutput()->prepare(request, id), CaptureError::Busy);
        QFile existing(dir.filePath(QString::fromStdString(id) + ".webm"));
        QVERIFY(existing.open(QIODevice::WriteOnly | QIODevice::NewOnly));
        QCOMPARE(existing.write("previous"), 8);
        existing.close();
        QCOMPARE(::write(output->descriptor(), "new", 3), 3);
        std::uint64_t bytes{};
        QCOMPARE(output->seal(bytes), CaptureError::None);
        QCOMPARE(bytes, 3U);
        QCOMPARE(output->publish(), CaptureError::Publication);
        QVERIFY(output->abandon());
        QVERIFY(existing.open(QIODevice::ReadOnly));
        QCOMPARE(existing.readAll(), QByteArray("previous"));
        QCOMPARE(QDir(dir.path()).entryList({"*.partial"}, QDir::Files).size(), 1);
    }

    void admissionAndRetry()
    {
        QTemporaryDir dir;
        Session session(makeGStreamer(), {}, ports());
        QSignalSpy library(&session.recorder(), &Recorder::published);
        const auto& capture = session.recordingState();
        QVERIFY(session.select(TestPattern{}));
        QVERIFY(QTest::qWaitFor([&] { return session.state().phase == Phase::Running; }));
        auto request = destination(dir);
        request.profile = Profile::Unsupported;
        QVERIFY(!session.startRecording(request));
        QCOMPARE(capture.error, CaptureError::Unsupported);
        // Privileged CI may bypass mode bits. Always exercise an unapproved volume too.
        if (::geteuid() != 0) {
            const auto permissions = QFile::permissions(dir.path());
            QVERIFY(QFile::setPermissions(dir.path(), QFile::ReadOwner | QFile::ExeOwner));
            QVERIFY(session.startRecording(destination(dir)));
            QVERIFY(QTest::qWaitFor([&] { return !session.recordingBusy(); }));
            QVERIFY(QFile::setPermissions(dir.path(), permissions));
            QCOMPARE(capture.error, CaptureError::Access);
        }
        QVERIFY(session.startRecording({"/proc", Profile::WebmVp8}));
        QVERIFY(QTest::qWaitFor([&] { return !session.recordingBusy(); }));
        QCOMPARE(capture.error, CaptureError::Access);
        QFile quota(dir.filePath("reserved"));
        QVERIFY(quota.open(QIODevice::ReadWrite));
        QVERIFY(quota.resize(static_cast<qint64>(videoQuota)));
        quota.close();
        QVERIFY(session.startRecording(destination(dir)));
        QVERIFY(QTest::qWaitFor([&] { return !session.recordingBusy(); }));
        QCOMPARE(capture.error, CaptureError::Space);
        QVERIFY(quota.remove());
        QCOMPARE(library.size(), 0);
        QCOMPARE(session.state().phase, Phase::Running);
        QVERIFY(session.startRecording(destination(dir)));
        session.stopRecording();
        QVERIFY(QTest::qWaitFor([&] { return !session.recordingBusy(); }));
        QCOMPARE(capture.phase, CapturePhase::Cancelled);
        QCOMPARE(QDir(dir.path()).entryList(QDir::Files).size(), 0);
        QVERIFY(session.startRecording(destination(dir)));
        QVERIFY(QTest::qWaitFor([&] { return capture.phase == CapturePhase::Active; }));
        session.stop();
        QVERIFY(QTest::qWaitFor([&] { return !session.active(); }));
        QCOMPARE(library.size(), 1);
    }

    void storageFaults_data()
    {
        QTest::addColumn<int>("fault");
        QTest::addColumn<int>("reason");
        QTest::newRow("stalled-storage") << int(Fault::Slow) << int(CaptureError::Overload);
        QTest::newRow("space-lost") << int(Fault::Exhausted) << int(CaptureError::Space);
        QTest::newRow("write-failed") << int(Fault::Write) << int(CaptureError::Write);
        QTest::newRow("flush-failed") << int(Fault::Seal) << int(CaptureError::Finalization);
        QTest::newRow("truncated-output") << int(Fault::Truncate) << int(CaptureError::Validation);
        QTest::newRow("publish-failed") << int(Fault::Publish) << int(CaptureError::Publication);
    }

    void storageFaults()
    {
        QFETCH(int, fault);
        QFETCH(int, reason);
        QTemporaryDir dir;
        const auto blocked = std::make_shared<std::atomic_bool>(false);
        const auto storage = [=] {
            return std::make_unique<FaultOutput>(static_cast<Fault>(fault), blocked);
        };
        Session session(makeGStreamer(), {}, {storage, webmWriter});
        QSignalSpy library(&session.recorder(), &Recorder::published);
        QVERIFY(session.select(TestPattern{}));
        QVERIFY(QTest::qWaitFor([&] { return session.state().phase == Phase::Running; }));
        QVERIFY(session.startRecording(destination(dir)));
        const auto& capture = session.recordingState();
        if (fault == int(Fault::Slow)) {
            QVERIFY(QTest::qWaitFor([&] { return blocked->load(); }));
            const auto before = session.state().delivered;
            QVERIFY(QTest::qWaitFor([&] { return session.state().delivered >= before + 6; }));
            QVERIFY(blocked->load());
        } else if (fault >= int(Fault::Seal)) {
            QVERIFY(QTest::qWaitFor([&] { return capture.phase == CapturePhase::Active; }));
            session.stopRecording();
        }
        QVERIFY(QTest::qWaitFor([&] { return !session.recordingBusy(); }));
        QCOMPARE(capture.phase, CapturePhase::Incomplete);
        QCOMPARE(capture.error, static_cast<CaptureError>(reason));
        QVERIFY(capture.peakQueueBytes <= queueBytes);
        QCOMPARE(library.size(), 0);
        QVERIFY(QDir(dir.path()).entryList({"*.webm"}, QDir::Files).isEmpty());
        QCOMPARE(session.state().phase, Phase::Running);
        const auto before = session.state().delivered;
        QVERIFY(QTest::qWaitFor([&] { return session.state().delivered > before; }));
        session.stop();
        QVERIFY(QTest::qWaitFor([&] { return !session.active(); }));
    }
};

QTEST_GUILESS_MAIN(RecordingTest)
#include "RecordingTest.moc"
