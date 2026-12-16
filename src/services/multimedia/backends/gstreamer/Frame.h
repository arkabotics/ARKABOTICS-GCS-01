#pragma once

#include <gcs/media/Backend.h>

#include <gst/gst.h>
#include <gst/video/video.h>

namespace gcs::video
{
// Borrow a sample during a streaming callback. The image retains its own mapped reference.
class FrameReader final
{
public:
    FrameReader() = default;
    ~FrameReader()
    {
        gst_clear_caps(&caps_);
    }
    FrameReader(const FrameReader&) = delete;
    FrameReader& operator=(const FrameReader&) = delete;
    [[nodiscard]] Error submitSample(GstSample* sample, const char* decoder, const Submit& submit);

private:
    GstCaps* caps_{};
    GstVideoInfo info_{};
    std::string colors_;
};
} // namespace gcs::video
