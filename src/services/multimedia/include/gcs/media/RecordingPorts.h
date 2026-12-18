#pragma once

#include <QtGui/QImage>
#include <atomic>
#include <functional>
#include <gcs/domain/media/Capture.h>
#include <memory>
#include <span>

namespace gcs::video
{
// The worker owns the destination. Only grant() runs on the writer's streaming thread,
// between encoder startup and shutdown. File descriptors are borrowed for that interval.
class Output
{
public:
    virtual ~Output() = default;
    virtual CaptureError prepare(const Destination& destination, const std::string& id) = 0;
    [[nodiscard]] virtual int descriptor() const = 0;
    virtual CaptureError grant(std::uint64_t bytes) = 0;
    [[nodiscard]] virtual bool warning() const = 0;
    // Synchronize, close and open the same artifact read-only.
    virtual CaptureError seal(std::uint64_t& bytes) = 0;
    virtual CaptureError publish() = 0;
    // Absent proof permits viewing only, never removal.
    [[nodiscard]] virtual std::string publishedIdentity() const
    {
        return {};
    }
    virtual bool abandon() = 0;
};

// A private raw slot follows the buffer through the ring, appsrc and converter.
// The last consumer returns its credit only after freeing the pixel allocation.
class RecordingFrame final
{
public:
    RecordingFrame(const QImage& input, std::shared_ptr<std::atomic_size_t> live)
        : live_(std::move(live)), occupancy(++*live_), pixels(input.copy())
    {
    }
    ~RecordingFrame()
    {
        pixels = {};
        --*live_;
    }
    RecordingFrame(const RecordingFrame&) = delete;
    RecordingFrame& operator=(const RecordingFrame&) = delete;

private:
    std::shared_ptr<std::atomic_size_t> live_;

public:
    const std::size_t occupancy;
    QImage pixels;
};

class Writer
{
public:
    virtual ~Writer() = default;
    // Downstream failure must close intake even when no next frame arrives.
    // The callback can run on a writer streaming thread and expires at finish.
    using ReportFault = std::function<void(CaptureError)>;
    virtual CaptureError open(Output& target, const Format& format, ReportFault report) = 0;
    virtual CaptureError push(std::unique_ptr<RecordingFrame> frame,
                              std::chrono::nanoseconds pts) = 0;
    // Release every native reference to Output before returning.
    virtual CaptureError finish() = 0;
    virtual bool verify(int descriptor, const Format& format,
                        std::span<const std::chrono::nanoseconds> timeline) = 0;
};

struct RecordingPorts {
    std::function<std::unique_ptr<Output>()> storage;
    std::function<std::unique_ptr<Writer>()> writer;
};
// Worker-only volume reading. A negative value means unavailable. The writer
// independently rechecks quota and reservation at admission and during capture.
[[nodiscard]] qint64 diskAvailable(const QString& directory, bool create);
[[nodiscard]] std::unique_ptr<Output> localOutput();
[[nodiscard]] std::unique_ptr<Writer> webmWriter();
} // namespace gcs::video
