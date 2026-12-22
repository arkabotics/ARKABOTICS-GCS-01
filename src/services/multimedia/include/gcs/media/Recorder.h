#pragma once
#include <gcs/media/RecordingPorts.h>

#include <QtCore/QMetaType>
#include <QtCore/QTimer>

namespace gcs::video
{
class Attempt;
class Feed;

// GUI-owned application interface. Delivery is connected before the preview inbox.
class Recorder final : public QObject
{
    Q_OBJECT
public:
    explicit Recorder(RecordingPorts ports);
    ~Recorder() override;
    void stop();
    [[nodiscard]] bool busy() const
    {
        return bool(attempt_);
    }
    [[nodiscard]] const CaptureState& state() const
    {
        return state_;
    }

signals:
    void changed();
    void published(const gcs::video::Artifact& artifact);
    void settled();

private:
    friend class Session;
    [[nodiscard]] bool start(const Snapshot& source, Destination destination);
    void interrupt();
    void refresh();
    void complete();
    [[nodiscard]] std::function<void()> lossHandler(std::uint64_t sessionId) const;
    using Tap = std::function<void(const Observation&, const QImage&)>;
    [[nodiscard]] Tap tap(std::uint64_t sessionId) const;

    RecordingPorts ports_;
    std::shared_ptr<Feed> feed_;
    std::shared_ptr<Attempt> attempt_;
    CaptureState state_;
    QTimer progress_;
};
} // namespace gcs::video
Q_DECLARE_METATYPE(gcs::video::Artifact)
