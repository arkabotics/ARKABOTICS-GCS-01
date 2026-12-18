#include "Frame.h"

#include <gst/video/video.h>

#include <bit>
#include <limits>
#include <memory>

namespace gcs::video
{
namespace
{
struct Mapping {
    GstBuffer* buffer{};
    GstMapInfo memory{};
    ~Mapping()
    {
        if (memory.data)
            gst_buffer_unmap(buffer, &memory);
        if (buffer)
            gst_buffer_unref(buffer);
    }
};
void release(void* handle)
{
    delete static_cast<Mapping*>(handle);
}
} // namespace

Error FrameReader::submitSample(GstSample* sample, const char* decoder, const Submit& submit)
{
    const auto arrival = Clock::now();
    auto* buffer = gst_sample_get_buffer(sample);
    auto* caps = gst_sample_get_caps(sample);
    auto& info = info_;
    if (!buffer || !caps || GST_BUFFER_FLAG_IS_SET(buffer, GST_BUFFER_FLAG_CORRUPTED))
        return Error::DecodeFailed;
    // Serialized appsink callback. Parse and retain one immutable negotiated format.
    if (!caps_) {
        if (!gst_video_info_from_caps(&info, caps))
            return Error::UnsupportedFormat;
        caps_ = gst_caps_ref(caps);
        auto* colors = gst_video_colorimetry_to_string(&info.colorimetry);
        colors_ = colors ? colors : "unknown";
        g_free(colors);
    } else if (caps_ != caps && !gst_caps_is_equal(caps_, caps)) {
        return Error::UnsupportedFormat;
    }
    if (GST_VIDEO_INFO_FORMAT(&info) != GST_VIDEO_FORMAT_BGRx ||
        std::endian::native != std::endian::little || info.width < 1 || info.width > 1920 ||
        info.height < 1 || info.height > 1080 || GST_VIDEO_INFO_IS_INTERLACED(&info) ||
        info.par_n <= 0 || info.par_d <= 0 || gst_buffer_n_memory(buffer) != 1 ||
        gst_buffer_get_video_crop_meta(buffer) ||
        info.colorimetry.transfer == GST_VIDEO_TRANSFER_SMPTE2084 ||
        info.colorimetry.transfer == GST_VIDEO_TRANSFER_ARIB_STD_B67)
        return Error::UnsupportedFormat;

    const auto* meta = gst_buffer_get_video_meta(buffer);
    if (meta && (meta->n_planes != 1 || meta->format != GST_VIDEO_FORMAT_BGRx ||
                 meta->width != static_cast<unsigned>(info.width) ||
                 meta->height != static_cast<unsigned>(info.height)))
        return Error::UnsupportedFormat;
    const auto offset = meta ? meta->offset[0] : info.offset[0];
    const int stride = meta ? meta->stride[0] : info.stride[0];
    const auto size = gst_buffer_get_size(buffer);
    if (size > 16 * 1024 * 1024 || offset > size || offset % 4 || stride % 4 ||
        stride < info.width * 4 ||
        static_cast<gsize>(stride) > (size - offset) / static_cast<gsize>(info.height))
        return Error::UnsupportedFormat;

    auto map = std::make_unique<Mapping>();
    map->buffer = gst_buffer_ref(buffer);
    if (!gst_buffer_map(buffer, &map->memory, GST_MAP_READ) || map->memory.size < size)
        return Error::OutputUnavailable;
    // The const overload prevents Qt from modifying the decoder's storage.
    const uchar* pixels = map->memory.data + offset;
    QImage image(pixels, info.width, info.height, stride, QImage::Format_RGB32, release, map.get());
    if (image.isNull())
        return Error::OutputUnavailable;
    map.release();
    Observation frame{{info.width, info.height, info.fps_n, info.fps_d, info.par_n, info.par_d,
                       stride, "BGRx", decoder, colors_},
                      {},
                      arrival};
    // The adapter selects these exact software factories or receives raw video.
    if (frame.format.decoder == "vp8dec" || frame.format.decoder == "openh264dec" ||
        frame.format.decoder == "raw")
        frame.format.hardwareDecodeUsed = false;
    const auto pts = GST_BUFFER_PTS(buffer);
    if (GST_CLOCK_TIME_IS_VALID(pts) && pts <= std::numeric_limits<std::int64_t>::max())
        frame.pts = std::chrono::nanoseconds(static_cast<std::int64_t>(pts));
    submit(std::move(frame), std::move(image));
    return Error::None;
}
} // namespace gcs::video
