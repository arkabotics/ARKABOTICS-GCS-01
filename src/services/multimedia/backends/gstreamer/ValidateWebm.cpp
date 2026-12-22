#include "Webm.h"
#include <gst/app/gstappsink.h>
#include <gst/video/video.h>

#include <QtCore/QFile>
#include <QtCore/QtEndian>

#include <QtCore/QThread>
#include <atomic>
#include <gcs/application/media/CapturePolicy.h>
#include <memory>
#include <span>
#include <vector>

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

// Each branch sees the same compressed stream before its bounded queue. Assign
// whole VP8 groups to one decoder. No decoded picture crosses a thread boundary.
struct Branch {
    unsigned index{};
    unsigned count{};
    unsigned group{};
    int width{};
    int height{};
    std::size_t visited{};
    std::vector<GstClockTime> expected;
    std::vector<GstClockTime> decoded;
    std::atomic_size_t progress{};
    bool invalid{};
};
using Owner = std::shared_ptr<Branch>;

void destroy(gpointer data)
{
    delete static_cast<Owner*>(data);
}

GstPadProbeReturn assign(GstPad*, GstPadProbeInfo* info, gpointer data)
{
    auto& b = **static_cast<Owner*>(data);
    auto* buffer = gst_pad_probe_info_get_buffer(info);
    if (!buffer || !GST_BUFFER_PTS_IS_VALID(buffer) || b.visited >= b.expected.size() ||
        GST_BUFFER_FLAG_IS_SET(buffer, GST_BUFFER_FLAG_CORRUPTED)) {
        b.invalid = true;
        return GST_PAD_PROBE_DROP;
    }
    if (!GST_BUFFER_FLAG_IS_SET(buffer, GST_BUFFER_FLAG_DELTA_UNIT))
        ++b.group;
    if (!b.group)
        b.invalid = true;
    const auto i = b.visited++;
    if (!b.group || (b.group - 1) % b.count != b.index)
        return GST_PAD_PROBE_DROP;
    b.expected[i] = GST_BUFFER_PTS(buffer);
    return GST_PAD_PROBE_OK;
}

GstFlowReturn inspect(GstAppSink* sink, gpointer data)
{
    auto& b = **static_cast<Owner*>(data);
    auto* sample = gst_app_sink_pull_sample(sink);
    if (!sample)
        return GST_FLOW_ERROR;
    auto* buffer = gst_sample_get_buffer(sample);
    GstVideoInfo info{};
    const auto i = b.progress.load();
    const bool valid = i < b.decoded.size() && buffer && GST_BUFFER_PTS_IS_VALID(buffer) &&
                       !GST_BUFFER_FLAG_IS_SET(buffer, GST_BUFFER_FLAG_CORRUPTED) &&
                       gst_video_info_from_caps(&info, gst_sample_get_caps(sample)) &&
                       info.width == b.width && info.height == b.height;
    if (valid) {
        b.decoded[i] = GST_BUFFER_PTS(buffer);
        ++b.progress;
    }
    gst_sample_unref(sample);
    return valid ? GST_FLOW_OK : GST_FLOW_ERROR;
}

bool matches(const Branch& branch, std::span<const std::chrono::nanoseconds> timeline)
{
    if (branch.invalid || branch.visited != timeline.size())
        return false;
    std::size_t decoded = 0;
    for (std::size_t i = 0; i < timeline.size(); ++i) {
        const auto pts = branch.expected[i];
        if (pts == GST_CLOCK_TIME_NONE)
            continue;
        const auto ns = static_cast<GstClockTime>(timeline[i].count());
        if (decoded >= branch.progress || branch.decoded[decoded++] != pts ||
            pts > ns + GST_MSECOND || pts + GST_MSECOND < ns)
            return false;
    }
    return decoded == branch.progress;
}

bool readFrames(GstElement* graph, const std::vector<Owner>& branches)
{
    if (gst_element_set_state(graph, GST_STATE_PLAYING) == GST_STATE_CHANGE_FAILURE)
        return false;
    auto* bus = gst_element_get_bus(graph);
    std::size_t previous = 0;
    bool ended = false;
    const auto deadline = Clock::now() + std::chrono::minutes(3);
    while (Clock::now() < deadline) {
        if (auto* message = gst_bus_timed_pop_filtered(bus, 3 * GST_SECOND, endMessages)) {
            ended = GST_MESSAGE_TYPE(message) == GST_MESSAGE_EOS;
            gst_message_unref(message);
            break;
        }
        std::size_t current = 0;
        for (const auto& branch : branches)
            current += branch->progress;
        if (current == previous)
            break;
        previous = current;
    }
    gst_object_unref(bus);
    return ended;
}
} // namespace

bool validateWebm(int fd, const Format& format, std::span<const std::chrono::nanoseconds> timeline)
{
    if (timeline.empty() || timeline.size() > maxFrames || !hasIndex(fd))
        return false;
    const unsigned count = timeline.size() >= 300 && QThread::idealThreadCount() >= 4 ? 3 : 1;
    QByteArray description("fdsrc name=reader ! matroskademux ! video/x-vp8 ! tee name=split ");
    std::vector<Owner> branches;
    for (unsigned i = 0; i < count; ++i) {
        const auto suffix = QByteArray::number(i);
        description +=
            "split. ! queue name=q" + suffix +
            " max-size-buffers=64 max-size-bytes=4194304 max-size-time=0 ! vp8dec threads=1 "
            "! appsink name=verify" +
            suffix + " max-buffers=1 sync=false async=false enable-last-sample=false ";
        auto b = std::make_shared<Branch>();
        b->width = format.width;
        b->height = format.height;
        b->index = i;
        b->count = count;
        b->expected.resize(timeline.size(), GST_CLOCK_TIME_NONE);
        b->decoded.resize(timeline.size());
        branches.push_back(std::move(b));
    }
    GError* error{};
    auto* graph = gst_parse_launch(description.constData(), &error);
    if (error || !graph) {
        g_clear_error(&error);
        if (graph)
            gst_object_unref(graph);
        return false;
    }
    auto* reader = gst_bin_get_by_name(GST_BIN(graph), "reader");
    g_object_set(reader, "fd", fd, nullptr);
    gst_object_unref(reader);
    bool ready = true;
    for (const auto& branch : branches) {
        const auto suffix = QByteArray::number(branch->index);
        auto* queue = gst_bin_get_by_name(GST_BIN(graph), ("q" + suffix).constData());
        auto* pad = gst_element_get_static_pad(queue, "sink");
        ready &= gst_pad_add_probe(pad, GST_PAD_PROBE_TYPE_BUFFER, assign, new Owner(branch),
                                   destroy) != 0;
        gst_object_unref(pad);
        gst_object_unref(queue);
        auto* sink = gst_bin_get_by_name(GST_BIN(graph), ("verify" + suffix).constData());
        GstAppSinkCallbacks callbacks{};
        callbacks.new_sample = inspect;
        gst_app_sink_set_callbacks(GST_APP_SINK(sink), &callbacks, new Owner(branch), destroy);
        gst_object_unref(sink);
    }
    const bool ok = ready && readFrames(graph, branches);
    const bool closed = gst_element_set_state(graph, GST_STATE_NULL) == GST_STATE_CHANGE_SUCCESS;
    gst_object_unref(graph);
    if (!ok || !closed)
        return false;
    std::size_t decoded = 0;
    for (const auto& branch : branches) {
        if (!matches(*branch, timeline))
            return false;
        decoded += branch->progress;
    }
    return decoded == timeline.size();
}
} // namespace gcs::video
