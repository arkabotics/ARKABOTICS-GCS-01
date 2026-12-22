#include "Pipeline.h"
#include "Frame.h"
#include "Rtsp.h"

#include <gst/app/gstappsink.h>

namespace gcs::video
{
// Native elements retain callback data independently of the owner's stack, even if a
// driver fails during teardown. The target pad has a weak parent link to the graph.
struct Pipeline::Callbacks {
    explicit Callbacks(const Submit& target) : submit(target) {}
    ~Callbacks()
    {
        if (sink)
            gst_object_unref(sink);
    }
    Submit submit;
    GstPad* sink{};
    const char* expected{};
    const char* decoder = "raw";
    std::atomic<Error> error{Error::None};
    FrameReader reader;
    std::atomic_bool additionalTracks{};
    std::atomic<GstClockTime> videoEnd{GST_CLOCK_TIME_NONE};
};

Pipeline::Pipeline(const Submit& submit)
    : callbacks_(std::make_shared<Callbacks>(submit)), graph_(gst_pipeline_new(nullptr))
{
}

Pipeline::~Pipeline()
{
    if (graph_)
        gst_object_unref(graph_);
}

GstElement* Pipeline::add(const char* factory)
{
    auto* element = gst_element_factory_make(factory, nullptr);
    if (!element)
        return nullptr;
    if (!gst_bin_add(GST_BIN(graph_), element)) {
        gst_object_unref(element);
        return nullptr;
    }
    return element;
}

void Pipeline::linkVideo(GstElement*, GstPad* pad, gpointer data)
{
    auto& self = **static_cast<SharedCallbacks*>(data);
    auto* caps = gst_pad_get_current_caps(pad);
    if (!caps)
        return;
    const auto* structure = gst_caps_get_structure(caps, 0);
    if (gst_structure_has_name(structure, self.expected)) {
        auto* sink = self.sink;
        int width{}, height{};
        if (gst_pad_is_linked(sink))
            self.additionalTracks = true;
        else if ((!gst_structure_get_int(structure, "width", &width) ||
                  !gst_structure_get_int(structure, "height", &height) || width < 1 || height < 1 ||
                  width > 1920 || height > 1080 || gst_pad_link(pad, sink) != GST_PAD_LINK_OK))
            self.error = Error::UnsupportedFormat;
    } else if (g_str_has_prefix(gst_structure_get_name(structure), "video/")) {
        self.error = Error::UnsupportedFormat;
    } else {
        self.additionalTracks = true;
    }
    gst_caps_unref(caps);
}

Error Pipeline::build(const Source& source)
{
    if (!graph_)
        return Error::BackendUnavailable;
    auto* sink = add("appsink");
    sink_ = sink;
    auto* convert = add("videoconvert");
    if (!sink || !convert)
        return Error::MissingPlugin;
    GstElement* raw{};
    if (const auto* config = std::get_if<Network>(&source)) {
        network_ = std::make_shared<Rtsp>();
        callbacks_->decoder = "openh264dec";
        raw = add(callbacks_->decoder);
        const auto status = attachRtsp(*config, add("rtspsrc"), add("rtph264depay"),
                                       add("h264parse"), add("queue"), raw, network_);
        if (status != Error::None)
            return status;
    } else
        switch (source_.input()) {
        case Input::Pattern: {
            raw = add("videotestsrc");
            if (!raw)
                return Error::MissingPlugin;
            const auto count = std::get<TestPattern>(source).frameLimit;
            g_object_set(raw, "is-live", TRUE, "num-buffers", count ? count : -1, nullptr);
            break;
        }
        case Input::Camera:
#ifdef Q_OS_WIN
            raw = add("mfvideosrc");
            if (!raw)
                return Error::MissingPlugin;
            g_object_set(raw, "device-index", static_cast<int>(std::get<Camera>(source).index),
                         nullptr);
#else
            raw = add("v4l2src");
            if (!raw)
                return Error::MissingPlugin;
            g_object_set(raw, "device", source_.device().toUtf8().constData(), nullptr);
#endif
            break;
        case Input::WebM:
        case Input::Mp4: {
            const bool vp8 = source_.input() == Input::WebM;
            auto* file = add("fdsrc");
            auto* demux = add(vp8 ? "matroskademux" : "qtdemux");
            callbacks_->decoder = vp8 ? "vp8dec" : "openh264dec";
            raw = add(callbacks_->decoder);
            auto* compressed = vp8 ? raw : add("h264parse");
            if (!file || !demux || !raw || !compressed)
                return Error::MissingPlugin;
            g_object_set(file, "fd", source_.descriptor(), nullptr);
            callbacks_->expected = vp8 ? "video/x-vp8" : "video/x-h264";
            callbacks_->sink = gst_element_get_static_pad(compressed, "sink");
            if (!callbacks_->sink)
                return Error::MissingPlugin;
            g_signal_connect_data(
                demux, "pad-added", G_CALLBACK(linkVideo), new SharedCallbacks(callbacks_),
                [](gpointer pointer, GClosure*) { delete static_cast<SharedCallbacks*>(pointer); },
                G_CONNECT_DEFAULT);
            if (!gst_element_link(file, demux) || (!vp8 && !gst_element_link(compressed, raw)))
                return Error::UnsupportedFormat;
            break;
        }
        }
    // Fixed factories and caps only. No launch strings, URI handlers or autoplugging.
    auto* input = gst_caps_from_string(
        !network_ && source_.input() == Input::Pattern
            ? "video/x-raw,format=BGRx,width=1280,height=720,framerate=30/1,pixel-aspect-ratio=1/1"
            : "video/x-raw,width=[1,1920],height=[1,1080],framerate=[5/1,60/"
              "1],interlace-mode=progressive");
    const bool linked = gst_element_link_filtered(raw, convert, input);
    gst_caps_unref(input);
    auto* output = gst_caps_from_string("video/x-raw,format=BGRx");
    gst_app_sink_set_caps(GST_APP_SINK(sink), output);
    gst_caps_unref(output);
    if (!linked || !gst_element_link(convert, sink))
        return Error::UnsupportedFormat;
    g_object_set(sink, "sync", network_ ? FALSE : TRUE, "max-buffers", 1u, "drop", FALSE,
                 "enable-last-sample", FALSE, "wait-on-eos", FALSE, nullptr);

    GstAppSinkCallbacks callbacks{};
    callbacks.new_sample = [](GstAppSink* app, gpointer data) {
        auto& self = **static_cast<SharedCallbacks*>(data);
        auto* sample = gst_app_sink_pull_sample(app);
        if (!sample)
            return GST_FLOW_EOS;
        Error error{};
        try {
            error = self.reader.submitSample(sample, self.decoder, self.submit);
        } catch (...) {
            // Never unwind a C++ exception across a GStreamer callback.
            error = Error::OutputUnavailable;
        }
        auto* buffer = gst_sample_get_buffer(sample);
        const auto* segment = gst_sample_get_segment(sample);
        GstClockTime end = GST_CLOCK_TIME_NONE;
        if (buffer && segment && segment->format == GST_FORMAT_TIME &&
            GST_BUFFER_PTS_IS_VALID(buffer) && GST_BUFFER_DURATION_IS_VALID(buffer)) {
            const auto pts =
                gst_segment_to_stream_time(segment, GST_FORMAT_TIME, GST_BUFFER_PTS(buffer));
            const auto duration = GST_BUFFER_DURATION(buffer);
            if (duration && pts < GST_CLOCK_TIME_NONE - duration)
                end = pts + duration;
        }
        self.videoEnd = end;
        gst_sample_unref(sample);
        if (error == Error::None)
            return GST_FLOW_OK;
        self.error = error;
        return GST_FLOW_ERROR;
    };
    gst_app_sink_set_callbacks(
        GST_APP_SINK(sink), &callbacks, new SharedCallbacks(callbacks_),
        [](gpointer pointer) { delete static_cast<SharedCallbacks*>(pointer); });
    return Error::None;
}

namespace
{
// GStreamer takes a bitmask. Flush discards queued output and accurate seek
// decodes from the preceding keyframe to the requested stream time.
constexpr auto seekFlags = static_cast<GstSeekFlags>(GST_SEEK_FLAG_FLUSH | GST_SEEK_FLAG_ACCURATE);

struct BusState {
    bool ended{};
    Failure failure;
};

gboolean handleBus(GstBus*, GstMessage* message, gpointer data)
{
    auto& state = *static_cast<BusState*>(data);
    switch (GST_MESSAGE_TYPE(message)) {
    case GST_MESSAGE_EOS:
        state.ended = true;
        break;
    case GST_MESSAGE_TAG: {
        GstTagList* tags{};
        gst_message_parse_tag(message, &tags);
        gchar* orientation{};
        if (gst_tag_list_get_string(tags, GST_TAG_IMAGE_ORIENTATION, &orientation) &&
            g_strcmp0(orientation, "rotate-0") != 0) {
            state.failure = {Error::UnsupportedFormat, Stage::Display};
            state.ended = true;
        }
        g_free(orientation);
        gst_tag_list_unref(tags);
        break;
    }
    case GST_MESSAGE_ERROR: {
        GError* error{};
        gst_message_parse_error(message, &error, nullptr);
        state.failure = {Error::DecodeFailed, Stage::Decode};
        if (error && error->domain == GST_RESOURCE_ERROR)
            state.failure = {Error::SourceUnavailable, Stage::Input};
        else if (error && error->domain == GST_STREAM_ERROR &&
                 (error->code == GST_STREAM_ERROR_TYPE_NOT_FOUND ||
                  error->code == GST_STREAM_ERROR_CODEC_NOT_FOUND ||
                  error->code == GST_STREAM_ERROR_FORMAT))
            state.failure = {Error::UnsupportedFormat, Stage::Decode};
        g_clear_error(&error);
        state.ended = true;
        break;
    }
    default:
        break;
    }
    return G_SOURCE_CONTINUE;
}
} // namespace

Failure Pipeline::watch(const std::stop_token& token)
{
    BusState state;
    auto* context = g_main_context_new();
    auto* bus = gst_element_get_bus(graph_);
    auto* watch = gst_bus_create_watch(bus);
    g_source_set_callback(watch, G_SOURCE_FUNC(handleBus), &state, nullptr);
    g_source_attach(watch, context);
    {
        // A wakeup interrupts blocking context iteration even with a silent source.
        std::stop_callback interrupt(token, [context] { g_main_context_wakeup(context); });
        if (offset_.count() &&
            (gst_element_set_state(graph_, GST_STATE_PAUSED) == GST_STATE_CHANGE_FAILURE ||
             gst_element_get_state(graph_, nullptr, nullptr, 2 * GST_SECOND) !=
                 GST_STATE_CHANGE_SUCCESS ||
             !gst_element_seek_simple(
                 graph_, GST_FORMAT_TIME, seekFlags,
                 std::chrono::duration_cast<std::chrono::nanoseconds>(offset_).count()))) {
            state.failure = {Error::UnsupportedFormat, Stage::Decode};
        } else if (gst_element_set_state(graph_, GST_STATE_PLAYING) == GST_STATE_CHANGE_FAILURE) {
            state.failure = {Error::SourceUnavailable, Stage::Input};
        } else {
            while (!token.stop_requested() && !state.ended)
                g_main_context_iteration(context, TRUE);
        }
    }
    g_source_destroy(watch);
    g_source_unref(watch);
    gst_object_unref(bus);
    g_main_context_unref(context);
    if (network_) {
        if (const auto error = network_->error.load(); error != Error::None)
            return {error, Stage::Input};
        if (network_->otherVideo && !network_->selected)
            return {Error::UnsupportedFormat, Stage::Input};
    }
    if (const auto error = callbacks_->error.load(); error != Error::None)
        return {error, error == Error::OutputUnavailable ? Stage::Display : Stage::Decode};
    if (state.ended && state.failure.code == Error::None &&
        (source_.input() == Input::Pattern || source_.input() == Input::Camera))
        return {Error::Interrupted, Stage::Input};
    // Container duration can include longer audio or subtitle tracks. Compare
    // only single-track, timed video at natural EOS, never a requested Stop.
    const auto end = callbacks_->videoEnd.load();
    gint64 duration{};
    if (state.ended && state.failure.code == Error::None && !token.stop_requested() &&
        !callbacks_->additionalTracks && GST_CLOCK_TIME_IS_VALID(end) &&
        gst_element_query_duration(sink_, GST_FORMAT_TIME, &duration) && duration > 0 &&
        end < static_cast<GstClockTime>(duration) &&
        static_cast<GstClockTime>(duration) - end > 2 * GST_MSECOND)
        return {Error::Interrupted, Stage::Input};
    return state.failure;
}

Result Pipeline::execute(const Source& source, const std::stop_token& token,
                         const LossHandler& lost)
{
    if (!valid(source))
        return {{Error::InvalidRequest, Stage::Admission}};
    if (!std::holds_alternative<Network>(source)) {
        if (const auto error = source_.open(source); error != Error::None)
            return {{error, Stage::Admission}};
    }
    if (const auto error = build(source); error != Error::None)
        return {{error, Stage::Input}};
    if (token.stop_requested())
        return {};
    if (const auto* clip = std::get_if<Clip>(&source))
        offset_ = clip->offset;
    auto failure = watch(token);
    if (network_ && (failure.code != Error::None || !token.stop_requested()))
        lost();
    // NULL retires streaming tasks before callback data and the open descriptor are destroyed.
    const auto result = gst_element_set_state(graph_, GST_STATE_NULL);
    if (!source_.unchanged() && failure.code == Error::None)
        failure = {Error::Interrupted, Stage::Input};
    return {failure, result != GST_STATE_CHANGE_SUCCESS};
}
} // namespace gcs::video
