#include "Webm.h"
#include <gcs/application/media/CapturePolicy.h>
#include <gcs/media/RecordingPorts.h>

#include <atomic>
#include <condition_variable>
#include <gst/app/gstappsrc.h>
#include <mutex>

namespace gcs::video
{

namespace
{
constexpr auto outputBuffers =
    static_cast<GstPadProbeType>(GST_PAD_PROBE_TYPE_BUFFER | GST_PAD_PROBE_TYPE_BUFFER_LIST);

class WebmWriter final : public Writer
{
public:
    ~WebmWriter() override
    {
        release();
    }
    CaptureError open(Output& target, const Format& format, ReportFault report) override;
    CaptureError push(std::unique_ptr<RecordingFrame> frame, std::chrono::nanoseconds pts) override;
    CaptureError finish() override;
    bool verify(int fd, const Format& format,
                std::span<const std::chrono::nanoseconds> timeline) override
    {
        return validateWebm(fd, format, timeline);
    }

private:
    static GstPadProbeReturn authorize(GstPad*, GstPadProbeInfo* info, gpointer data);
    bool release();
    void fail(CaptureError error);
    ReportFault report_;
    GstElement* graph_{};
    GstElement* input_{};
    GstBus* bus_{};
    Output* target_{};
    std::atomic<CaptureError> fault_{CaptureError::None};
    GstClockTime period_{};
    bool started_{};
    std::mutex demandLock_;
    std::condition_variable demand_;
    bool hungry_{};
};

void WebmWriter::fail(CaptureError error)
{
    auto expected = CaptureError::None;
    if (error == CaptureError::None || !fault_.compare_exchange_strong(expected, error))
        return;
    // Report on the detecting thread before a later capacity failure can obscure it.
    report_(error);
    std::lock_guard guard(demandLock_);
    demand_.notify_one();
}

GstPadProbeReturn WebmWriter::authorize(GstPad*, GstPadProbeInfo* info, gpointer data)
{
    auto& writer = *static_cast<WebmWriter*>(data);
    if (writer.fault_ != CaptureError::None)
        return GST_PAD_PROBE_DROP;
    const auto bytes =
        (info->type & GST_PAD_PROBE_TYPE_BUFFER_LIST)
            ? gst_buffer_list_calculate_size(gst_pad_probe_info_get_buffer_list(info))
            : gst_buffer_get_size(gst_pad_probe_info_get_buffer(info));
    try {
        writer.fail(writer.target_->grant(bytes));
    } catch (...) {
        writer.fail(CaptureError::Write);
    }
    return writer.fault_ == CaptureError::None ? GST_PAD_PROBE_OK : GST_PAD_PROBE_DROP;
}

bool WebmWriter::release()
{
    bool ok = true;
    if (graph_)
        ok = gst_element_set_state(graph_, GST_STATE_NULL) == GST_STATE_CHANGE_SUCCESS;
    if (bus_)
        gst_bus_set_sync_handler(bus_, nullptr, nullptr, nullptr);
    gst_clear_object(&input_);
    gst_clear_object(&bus_);
    gst_clear_object(&graph_);
    return ok;
}

CaptureError WebmWriter::open(Output& target, const Format& format, ReportFault report)
{
    if (!encodable(format))
        return CaptureError::Unsupported;
    if (!gst_init_check(nullptr, nullptr, nullptr))
        return CaptureError::Unavailable;
    target_ = &target;
    report_ = std::move(report);
    // Constant graph. The user path never reaches the parser. Only this worker
    // waits for appsrc demand. Bound that wait even on a downstream error.
    GError* error{};
    graph_ = gst_parse_launch(
        "appsrc name=frames format=time is-live=true max-bytes=0 max-buffers=1 block=false "
        "! videoconvert ! video/x-raw,format=I420 ! vp8enc name=encoder deadline=1 "
        "lag-in-frames=0 keyframe-max-dist=30 dropframe-threshold=0 "
        "! webmmux streamable=false timecodescale=1000000 ! fdsink name=output sync=false "
        "async=false",
        &error);
    if (error || !graph_) {
        g_clear_error(&error);
        return CaptureError::Unavailable;
    }
    input_ = gst_bin_get_by_name(GST_BIN(graph_), "frames");
    GstAppSrcCallbacks callbacks{};
    callbacks.need_data = [](GstAppSrc*, guint, gpointer context) {
        auto& writer = *static_cast<WebmWriter*>(context);
        std::lock_guard guard(writer.demandLock_);
        writer.hungry_ = true;
        writer.demand_.notify_one();
    };
    gst_app_src_set_callbacks(GST_APP_SRC(input_), &callbacks, this, nullptr);
    auto* encoder = gst_bin_get_by_name(GST_BIN(graph_), "encoder");
    auto* file = gst_bin_get_by_name(GST_BIN(graph_), "output");
    // Fixed profile per geometry. See the speed/quality comparison in the media budget.
    // Never switch settings in response to a full queue.
    const bool wide = format.width > 1280;
    g_object_set(encoder, "target-bitrate", wide ? 10000000 : 6000000, "threads", wide ? 4 : 2,
                 "cpu-used", wide ? 12 : 6, nullptr);
    g_object_set(file, "fd", target.descriptor(), nullptr);
    auto* pad = gst_element_get_static_pad(file, "sink");
    const auto hook = gst_pad_add_probe(pad, outputBuffers, authorize, this, nullptr);
    gst_object_unref(pad);
    gst_object_unref(file);
    gst_object_unref(encoder);
    if (!hook)
        return CaptureError::Unavailable;
    auto* caps = gst_caps_new_simple(
        "video/x-raw", "format", G_TYPE_STRING, "BGRx", "width", G_TYPE_INT, format.width, "height",
        G_TYPE_INT, format.height, "framerate", GST_TYPE_FRACTION, format.rateNumerator,
        format.rateDenominator, "pixel-aspect-ratio", GST_TYPE_FRACTION, format.aspectWidth,
        format.aspectHeight, nullptr);
    gst_app_src_set_caps(GST_APP_SRC(input_), caps);
    gst_caps_unref(caps);
    period_ = static_cast<GstClockTime>(framePeriod(format).count());
    bus_ = gst_element_get_bus(graph_);
    gst_bus_set_sync_handler(
        bus_,
        [](GstBus*, GstMessage* message, gpointer data) {
            if (GST_MESSAGE_TYPE(message) == GST_MESSAGE_ERROR)
                static_cast<WebmWriter*>(data)->fail(CaptureError::Write);
            return GST_BUS_PASS;
        },
        this, nullptr);
    if (gst_element_set_state(graph_, GST_STATE_PLAYING) == GST_STATE_CHANGE_FAILURE)
        return CaptureError::Unavailable;
    return CaptureError::None;
}

CaptureError WebmWriter::push(std::unique_ptr<RecordingFrame> frame, std::chrono::nanoseconds pts)
{
    if (fault_ != CaptureError::None)
        return fault_.load();
    // Need-data signals an empty queue. A single producer checks actual depth as
    // a callback can also belong to the preceding delivery.
    const auto deadline = Clock::now() + std::chrono::milliseconds(500);
    while (gst_app_src_get_current_level_buffers(GST_APP_SRC(input_)) > 0) {
        if (fault_ != CaptureError::None)
            return fault_.load();
        std::unique_lock lock(demandLock_);
        if (!demand_.wait_until(lock, deadline,
                                [this] { return hungry_ || fault_ != CaptureError::None; })) {
            lock.unlock();
            if (gst_app_src_get_current_level_buffers(GST_APP_SRC(input_)) > 0)
                return fault_ != CaptureError::None ? fault_.load() : CaptureError::Overload;
        } else {
            hungry_ = false;
        }
    }
    if (fault_ != CaptureError::None)
        return fault_.load();
    if (auto* error = gst_bus_pop_filtered(bus_, GST_MESSAGE_ERROR)) {
        gst_message_unref(error);
        return CaptureError::Write;
    }
    // This is private, tightly packed recorder storage. Transfer its lifetime to appsrc.
    const auto bytes = static_cast<gsize>(frame->pixels.sizeInBytes());
    auto* buffer = gst_buffer_new_wrapped_full(
        GST_MEMORY_FLAG_READONLY, frame->pixels.bits(), bytes, 0, bytes, frame.get(),
        [](gpointer p) { delete static_cast<RecordingFrame*>(p); });
    if (!buffer)
        return CaptureError::Overload;
    frame.release();
    GST_BUFFER_PTS(buffer) = static_cast<GstClockTime>(pts.count());
    GST_BUFFER_DURATION(buffer) = period_;
    started_ = true;
    return gst_app_src_push_buffer(GST_APP_SRC(input_), buffer) == GST_FLOW_OK
               ? CaptureError::None
               : CaptureError::Write;
}

CaptureError WebmWriter::finish()
{
    bool eos = !started_;
    if (started_ && gst_app_src_end_of_stream(GST_APP_SRC(input_)) == GST_FLOW_OK) {
        if (auto* message = gst_bus_timed_pop_filtered(bus_, 5 * GST_SECOND, endMessages)) {
            eos = GST_MESSAGE_TYPE(message) == GST_MESSAGE_EOS;
            gst_message_unref(message);
        }
    }
    const bool stopped = release();
    if (fault_ != CaptureError::None)
        return fault_.load();
    return eos && stopped ? CaptureError::None : CaptureError::Finalization;
}
} // namespace

std::unique_ptr<Writer> webmWriter()
{
    return std::make_unique<WebmWriter>();
}
} // namespace gcs::video
