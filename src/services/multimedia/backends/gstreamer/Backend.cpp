#include "Pipeline.h"
#include <gcs/media/GStreamer.h>

#include <algorithm>
#include <bit>
#include <initializer_list>

namespace gcs::video
{
namespace
{
bool has(std::initializer_list<const char*> names)
{
    return std::all_of(names.begin(), names.end(), [](const char* name) {
        auto* factory = gst_element_factory_find(name);
        if (!factory)
            return false;
        gst_object_unref(factory);
        return true;
    });
}

class GStreamer final : public Backend
{
public:
    Capabilities inspect() const override
    {
        Capabilities info;
        if (!gst_init_check(nullptr, nullptr, nullptr))
            return info;
        gchar* version = gst_version_string();
        info.engine = version;
        g_free(version);
        info.initialized = true;
        auto* tracers = gst_tracing_get_active_tracers();
        for (auto* it = tracers; it && info.activeTracers.size() < 200; it = it->next) {
            if (!info.activeTracers.empty())
                info.activeTracers += ", ";
            info.activeTracers += G_OBJECT_TYPE_NAME(it->data);
        }
        g_list_free_full(tracers, gst_object_unref);
        auto* factories = gst_element_factory_list_get_elements(
            GST_ELEMENT_FACTORY_TYPE_DECODER | GST_ELEMENT_FACTORY_TYPE_MEDIA_VIDEO, GST_RANK_NONE);
        for (auto* it = factories; it; it = it->next)
            if (gst_element_factory_list_is_type(GST_ELEMENT_FACTORY(it->data),
                                                 GST_ELEMENT_FACTORY_TYPE_HARDWARE))
                ++info.hardwareDecoderFactories;
        gst_plugin_feature_list_free(factories);
        if (std::endian::native != std::endian::little || !has({"appsink", "videoconvert"}))
            return info;
        info.rtspH264 = has({"rtspsrc", "rtpbin", "rtpjitterbuffer", "rtph264depay", "h264parse",
                             "openh264dec", "capsfilter", "queue"});
        info.pattern = has({"videotestsrc"});
#if defined(Q_OS_LINUX) || defined(Q_OS_WIN)
        info.webmVp8 = has({"fdsrc", "matroskademux", "vp8dec"});
        info.mp4H264 = has({"fdsrc", "qtdemux", "h264parse", "openh264dec"});
        info.webmRecording =
            info.webmVp8 && has({"appsrc", "vp8enc", "webmmux", "fdsink", "tee", "queue"});
#ifdef Q_OS_WIN
        info.cameraAdapter = has({"mfvideosrc"});
#else
        info.cameraAdapter = has({"v4l2src"});
#endif
#endif
        return info;
    }

    Preview preview(const Clip& clip) const override
    {
        if (!valid(clip) || !gst_init_check(nullptr, nullptr, nullptr))
            return {};
        return Pipeline({}).preview(clip);
    }

    Result run(const Source& source, const Submit& submit, std::stop_token stop,
               const LossHandler& lost) const override
    {
        if (!gst_init_check(nullptr, nullptr, nullptr))
            return {{Error::BackendUnavailable, Stage::Admission}};
        if (stop.stop_requested())
            return {};
        return Pipeline(submit).execute(source, stop, lost);
    }
};
} // namespace

std::shared_ptr<const Backend> makeGStreamer()
{
    return std::make_shared<GStreamer>();
}
} // namespace gcs::video
