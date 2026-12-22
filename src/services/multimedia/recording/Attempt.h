#pragma once
#include <gcs/application/media/CapturePolicy.h>
#include <gcs/media/Recorder.h>

#include <array>
#include <condition_variable>
#include <mutex>

namespace gcs::video
{
// One writer per attempt. Protected fields never guard a codec or filesystem call.
class Attempt final
{
public:
    Attempt(CaptureState initial, Destination destination, RecordingPorts ports);
    [[nodiscard]] std::uint64_t sessionId() const
    {
        return state_.artifact.sessionId;
    }
    void offer(const Observation& frame, const QImage& image);
    void seal(CaptureError error);
    CaptureState snapshot();
    void run();

private:
    struct Entry {
        std::unique_ptr<RecordingFrame> frame;
        std::chrono::nanoseconds pts{};
        Clock::time_point arrival;
    };
    void sealLocked(CaptureError error, Pressure cause = Pressure::None);
    const Clock::time_point requested_ = Clock::now();
    void checkDeadlines();
    bool take(Entry& entry);
    CaptureError write(Output& output, Writer& writer);
    void finish(CaptureError error, bool cleanupFailed);

    const Destination destination_;
    const RecordingPorts ports_;
    const Format format_;
    const std::uint64_t bytes_;
    const std::size_t capacity_;
    const std::shared_ptr<std::atomic_size_t> live_ = std::make_shared<std::atomic_size_t>(0);
    std::mutex mutex_;
    std::condition_variable ready_;
    CaptureState state_;
    std::array<Entry, 32> queue_{};
    std::size_t head_{};
    std::size_t count_{};
    bool sealed_{};
    bool pushing_{};
    Clock::time_point pushStart_;
    Clock::time_point armed_;
    Clock::time_point stopped_;
    std::optional<std::chrono::nanoseconds> origin_;
    std::chrono::nanoseconds last_{};
};
} // namespace gcs::video
