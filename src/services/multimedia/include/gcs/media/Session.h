#pragma once

#include <gcs/application/media/Lifecycle.h>
#include <gcs/contracts/VideoRecording.h>
#include <gcs/domain/media/SourcePolicy.h>
#include <gcs/media/Backend.h>
#include <gcs/media/Recorder.h>

#include <QtCore/QFutureWatcher>
#include <QtCore/QThreadPool>
#include <QtCore/QTimer>

namespace gcs::video
{
class Inbox;
// GUI owner, one outstanding run and one optional replacement. Empty images revoke display.
class Session final : public QObject, public RecordingControl
{
    Q_OBJECT
public:
    using Display = std::function<void(QImage)>;
    Session(std::shared_ptr<const Backend> backend, Display display, RecordingPorts ports = {},
            QThreadPool* pool = QThreadPool::globalInstance());
    ~Session() override;
    [[nodiscard]] bool select(Source source);
    void stop();
    void setDisplay(Display display);
    void outputFailed();
    [[nodiscard]] bool displayFailed() const
    {
        return displayFailed_;
    }
    [[nodiscard]] bool startRecording(Destination destination) override;
    void stopRecording() override
    {
        if (network_ && !currentFrame(state(), Clock::now()))
            recorder_.interrupt();
        else
            recorder_.stop();
    }
    const CaptureState& recordingState() const override
    {
        return recorder_.state();
    }
    bool recordingBusy() const override
    {
        return recorder_.busy();
    }
    [[nodiscard]] Recorder& recorder()
    {
        return recorder_;
    }
    [[nodiscard]] const Snapshot& state() const
    {
        return lifecycle_.state();
    }
    [[nodiscard]] bool active() const
    {
        return lifecycle_.active() || retry_.isActive() || recorder_.busy();
    }

signals:
    void changed();
    void settled();
    void positionChanged(qint64 milliseconds);

private:
    void start(Source source);
    void cancel(Failure reason = {});
    void drain();
    void tick();
    void schedule();
    void finish();

    std::shared_ptr<const Backend> backend_;
    QThreadPool* pool_; // Borrowed through settlement.
    Display display_;
    Recorder recorder_;
    bool displayFailed_{};
    bool file_{};
    qint64 position_{-1};
    Lifecycle lifecycle_;
    std::optional<Source> next_;
    std::shared_ptr<Inbox> inbox_;
    std::stop_source cancel_;
    QFutureWatcher<Result> worker_;
    QTimer deadline_;
    QTimer retry_;
    std::optional<Network> network_;
    unsigned retries_{};
    bool disconnecting_{};
};
} // namespace gcs::video
