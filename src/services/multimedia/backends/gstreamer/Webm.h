#pragma once
#include <gcs/domain/media/Video.h>
#include <gst/gst.h>

#include <span>

namespace gcs::video
{
// GStreamer takes message and pad filters as bitwise combinations of its C flags.
inline constexpr auto endMessages =
    static_cast<GstMessageType>(GST_MESSAGE_ERROR | GST_MESSAGE_EOS);

[[nodiscard]] bool validateWebm(int fd, const Format& format,
                                std::span<const std::chrono::nanoseconds> timeline);
} // namespace gcs::video
