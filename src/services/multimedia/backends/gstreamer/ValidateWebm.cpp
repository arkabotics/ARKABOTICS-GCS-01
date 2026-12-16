#include "Webm.h"
#include <gst/app/gstappsink.h>
#include <gst/video/video.h>

#include <QtCore/QFile>
#include <QtCore/QtEndian>

#include <span>

namespace gcs::video
{
namespace
{
// Deliberately narrow reader for our own seekable webmmux output. Require the
// finalized segment length and a SeekHead reference resolving to a Cues element.
bool hasIndex(int fd)
{
    QFile file;
    if (!file.open(fd, QIODevice::ReadOnly | QIODevice::Unbuffered, QFileDevice::DontCloseHandle))
        return false;
    const auto head = file.read(4096);
    const auto segment = head.indexOf(QByteArray::fromHex("18538067"));
    const auto cues = head.indexOf(QByteArray::fromHex("53ab841c53bb6b53ac88"));
    if (segment < 0 || segment + 12 > head.size() || cues < 0 || cues + 18 > head.size())
        return false;
    const auto size = qFromBigEndian<quint64>(head.constData() + segment + 4);
    const auto offset = qFromBigEndian<quint64>(head.constData() + cues + 10);
    const auto body = segment + 12;
    if (file.size() <= body ||
        size != 0x0100000000000000ULL + static_cast<quint64>(file.size() - body) ||
        offset >= static_cast<quint64>(file.size() - body))
        return false;
    return file.seek(body + static_cast<qint64>(offset)) &&
           file.read(4) == QByteArray::fromHex("1c53bb6b") && file.seek(0);
}

bool readFrames(GstElement* graph, GstAppSink* sink, const Format& format,
                std::span<const std::chrono::nanoseconds> timeline)
{
    if (gst_element_set_state(graph, GST_STATE_PLAYING) == GST_STATE_CHANGE_FAILURE)
        return false;
    for (const auto expected : timeline) {
        auto* sample = gst_app_sink_try_pull_sample(sink, 3 * GST_SECOND);
        if (!sample)
            return false;
        auto* buffer = gst_sample_get_buffer(sample);
        GstVideoInfo info{};
        const auto ns = static_cast<guint64>(expected.count());
        const bool valid = buffer && GST_BUFFER_PTS_IS_VALID(buffer) &&
                           !GST_BUFFER_FLAG_IS_SET(buffer, GST_BUFFER_FLAG_CORRUPTED) &&
                           GST_BUFFER_PTS(buffer) <= ns + GST_MSECOND &&
                           GST_BUFFER_PTS(buffer) + GST_MSECOND >= ns &&
                           gst_video_info_from_caps(&info, gst_sample_get_caps(sample)) &&
                           info.width == format.width && info.height == format.height;
        gst_sample_unref(sample);
        if (!valid)
            return false;
    }
    auto* bus = gst_element_get_bus(graph);
    auto* message = gst_bus_timed_pop_filtered(bus, 3 * GST_SECOND, endMessages);
    const bool ended =
        message && GST_MESSAGE_TYPE(message) == GST_MESSAGE_EOS && gst_app_sink_is_eos(sink);
    if (message)
        gst_message_unref(message);
    gst_object_unref(bus);
    return ended;
}
} // namespace

bool validateWebm(int fd, const Format& format, std::span<const std::chrono::nanoseconds> timeline)
{
    if (timeline.empty() || !hasIndex(fd))
        return false;
    GError* error{};
    auto* graph =
        gst_parse_launch("fdsrc name=reader ! matroskademux ! video/x-vp8 ! vp8dec "
                         "! appsink name=verify max-buffers=1 sync=false enable-last-sample=false",
                         &error);
    if (error || !graph) {
        g_clear_error(&error);
        if (graph)
            gst_object_unref(graph);
        return false;
    }
    auto* reader = gst_bin_get_by_name(GST_BIN(graph), "reader");
    g_object_set(reader, "fd", fd, nullptr);
    gst_object_unref(reader);
    auto* sink = gst_bin_get_by_name(GST_BIN(graph), "verify");
    const bool ok = readFrames(graph, GST_APP_SINK(sink), format, timeline);
    const bool closed = gst_element_set_state(graph, GST_STATE_NULL) == GST_STATE_CHANGE_SUCCESS;
    gst_object_unref(sink);
    gst_object_unref(graph);
    return ok && closed;
}
} // namespace gcs::video
