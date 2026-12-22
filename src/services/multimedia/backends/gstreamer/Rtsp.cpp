#include "Rtsp.h"

namespace gcs::video
{
namespace
{
using State = std::shared_ptr<Rtsp>;
struct Binding {
    State state;
    GstPad* input;
    ~Binding()
    {
        gst_object_unref(input);
    }
};

// Start draining ordered TCP packets before the jitter window fills.
// Waiting a full window for startup can discard the first keyframe.
void tuneBuffer(GstElement*, GstElement* jitter, guint, guint, gpointer)
{
    g_object_set(jitter, "faststart-min-packets", 2u, nullptr);
}

void tuneManager(GstElement*, GstElement* manager, gpointer)
{
    g_signal_connect(manager, "new-jitterbuffer", G_CALLBACK(tuneBuffer), nullptr);
}

bool h264(const GstStructure* caps)
{
    return g_strcmp0(gst_structure_get_string(caps, "media"), "video") == 0 &&
           g_strcmp0(gst_structure_get_string(caps, "encoding-name"), "H264") == 0;
}

gboolean selectStream(GstElement*, guint, GstCaps* caps, gpointer data)
{
    if (!caps || gst_caps_is_empty(caps))
        return FALSE;
    auto& state = **static_cast<State*>(data);
    const auto* s = gst_caps_get_structure(caps, 0);
    if (h264(s))
        return !state.selected.exchange(true);
    if (g_strcmp0(gst_structure_get_string(s, "media"), "video") == 0)
        state.otherVideo = true;
    return FALSE;
}

void linkStream(GstElement*, GstPad* pad, gpointer data)
{
    auto& target = *static_cast<Binding*>(data);
    auto* caps = gst_pad_get_current_caps(pad);
    if (!caps)
        return;
    if (!gst_caps_is_empty(caps) &&
        gst_structure_has_name(gst_caps_get_structure(caps, 0), "application/x-rtp") &&
        h264(gst_caps_get_structure(caps, 0)) && gst_pad_link(pad, target.input) != GST_PAD_LINK_OK)
        target.state->error = Error::UnsupportedFormat;
    gst_caps_unref(caps);
}

// Inspect post-jitter RTP before depayloading. Never let concealment bridge a
// detected loss into a successful recording. Bound even a missing marker bit.
GstPadProbeReturn checkPacket(GstPad* pad, GstPadProbeInfo* info, gpointer data)
{
    auto& state = **static_cast<State*>(data);
    if (state.error != Error::None)
        return GST_PAD_PROBE_DROP;
    auto* buffer = gst_pad_probe_info_get_buffer(info);
    guint8 header[12]{};
    constexpr gsize limit = 4 * 1024 * 1024;
    if (buffer && gst_buffer_extract(buffer, 0, header, sizeof header) == sizeof header &&
        (header[0] >> 6) == 2 && !GST_BUFFER_FLAG_IS_SET(buffer, GST_BUFFER_FLAG_CORRUPTED) &&
        gst_buffer_get_size(buffer) <= limit - state.bytes) {
        const auto sequence = static_cast<guint16>(header[2] * 256 + header[3]);
        if (!state.sequence || (sequence == static_cast<guint16>(*state.sequence + 1) &&
                                !GST_BUFFER_FLAG_IS_SET(buffer, GST_BUFFER_FLAG_DISCONT))) {
            state.sequence = sequence;
            state.bytes = header[1] & 0x80 ? 0 : state.bytes + gst_buffer_get_size(buffer);
            return GST_PAD_PROBE_OK;
        }
    }
    state.error = Error::Interrupted;
    if (auto* element = gst_pad_get_parent_element(pad)) {
        GST_ELEMENT_ERROR(element, STREAM, FAILED, ("RTP discontinuity"), (nullptr));
        gst_object_unref(element);
    }
    return GST_PAD_PROBE_DROP;
}
} // namespace

Error attachRtsp(const Network& config, GstElement* source, GstElement* depay, GstElement* parser,
                 GstElement* queue, GstElement* decoder, const std::shared_ptr<Rtsp>& state)
{
    if (!source || !depay || !parser || !queue || !decoder)
        return Error::MissingPlugin;
    // Resolve the documented flags nickname via the property type. No URI
    // autoplugging, launch parser, SDP-selected decoder or shell invocation.
    gst_util_set_object_arg(G_OBJECT(source), "protocols", "tcp");
    g_object_set(source, "location", config.endpoint.c_str(), "latency", config.latencyMs,
                 "drop-on-latency", TRUE, "tcp-timeout", guint64{2000000}, "teardown-timeout",
                 guint64{100000000}, nullptr);
    g_signal_connect(source, "new-manager", G_CALLBACK(tuneManager), nullptr);
    auto* pad = gst_element_get_static_pad(depay, "sink");
    if (!pad)
        return Error::MissingPlugin;
    const auto hook =
        gst_pad_add_probe(pad, GST_PAD_PROBE_TYPE_BUFFER, checkPacket, new State(state),
                          [](gpointer p) { delete static_cast<State*>(p); });
    g_signal_connect_data(
        source, "select-stream", G_CALLBACK(selectStream), new State(state),
        [](gpointer p, GClosure*) { delete static_cast<State*>(p); }, G_CONNECT_DEFAULT);
    g_signal_connect_data(
        source, "pad-added", G_CALLBACK(linkStream), new Binding{state, pad},
        [](gpointer p, GClosure*) { delete static_cast<Binding*>(p); }, G_CONNECT_DEFAULT);
    // Isolate RTP admission from short decoder/GUI scheduling stalls. One
    // non-leaky queue of compressed access units, never a second raw inbox.
    g_object_set(queue, "max-size-buffers", 6u, "max-size-bytes", 4u * 1024 * 1024, "max-size-time",
                 guint64{200 * GST_MSECOND}, nullptr);
    auto* caps = gst_caps_from_string(
        "video/x-h264,alignment=au,width=[16,1920],height=[16,1080],framerate=[5/1,60/1]");
    const bool linked = hook && gst_element_link(depay, parser) &&
                        gst_element_link_filtered(parser, queue, caps) &&
                        gst_element_link(queue, decoder);
    gst_caps_unref(caps);
    return linked ? Error::None : Error::UnsupportedFormat;
}
} // namespace gcs::video
