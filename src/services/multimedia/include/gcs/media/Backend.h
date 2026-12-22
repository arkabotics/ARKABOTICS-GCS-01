#pragma once

#include <gcs/domain/media/Video.h>

#include <QtGui/QImage>

#include <functional>
#include <memory>
#include <stop_token>

namespace gcs::video
{
// Internal service boundary. One serialized producer feeds recording and display with immutable
// images. Backends must quiesce their callbacks before run returns.
// Synchronously seal the matching tap before potentially slow network teardown.
using LossHandler = std::function<void()>;
using Submit = std::function<void(Observation, QImage)>;
struct Result {
    Failure failure;
    bool cleanupFailed{};
};

struct Capabilities {
    std::string engine;
    bool initialized{};
    bool pattern{};
    bool webmVp8{};
    bool mp4H264{};
    bool cameraAdapter{};
    bool webmRecording{};
    int hardwareDecoderFactories{};
    std::string activeTracers{};
    bool rtspH264{};
};

struct Preview {
    QImage image;
    std::chrono::milliseconds duration{};
    int width{};
    int height{};
    QString codec;
    Error error{Error::UnsupportedFormat};
};
class Backend
{
public:
    virtual ~Backend() = default;
    // Bounded, worker-only metadata and thumbnail request.
    [[nodiscard]] virtual Preview preview(const Clip&) const
    {
        return {};
    }
    // Both operations run outside the GUI event loop.
    [[nodiscard]] virtual Capabilities inspect() const = 0;
    [[nodiscard]] virtual Result run(const Source& source, const Submit& submit,
                                     std::stop_token stop, const LossHandler& lost) const = 0;
};
} // namespace gcs::video
