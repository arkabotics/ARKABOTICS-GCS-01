#pragma once

#include <atomic>
#include <gcs/domain/media/Video.h>
#include <gst/gst.h>
#include <memory>

namespace gcs::video
{
// Shared by the worker, the RTSP signals and one serialized RTP pad.
// Does not own the graph or application objects.
struct Rtsp {
    std::atomic<Error> error{};
    std::atomic_bool selected{};
    std::atomic_bool otherVideo{};
    std::optional<guint16> sequence;
    gsize bytes{};
};
[[nodiscard]] Error attachRtsp(const Network& config, GstElement* source, GstElement* depay,
                               GstElement* parser, GstElement* queue, GstElement* decoder,
                               const std::shared_ptr<Rtsp>& state);
} // namespace gcs::video
