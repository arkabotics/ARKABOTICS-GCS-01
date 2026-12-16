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
        if (std::endian::native != std::endian::little || !has({"appsink", "videoconvert"}))
            return info;
        info.pattern = has({"videotestsrc"});
#ifdef Q_OS_LINUX
        info.webmVp8 = has({"fdsrc", "matroskademux", "vp8dec"});
        info.mp4H264 = has({"fdsrc", "qtdemux", "h264parse", "openh264dec"});
        info.webmRecording = info.webmVp8 && has({"appsrc", "vp8enc", "webmmux", "fdsink"});
        info.cameraAdapter = has({"v4l2src"});
#endif
        return info;
    }

    Result run(const Source& source, const Submit& submit, std::stop_token stop) const override
    {
        if (!gst_init_check(nullptr, nullptr, nullptr))
            return {{Error::BackendUnavailable, Stage::Admission}};
        if (stop.stop_requested())
            return {};
        return Pipeline(submit).execute(source, stop);
    }
};
} // namespace

std::shared_ptr<const Backend> makeGStreamer()
{
    return std::make_shared<GStreamer>();
}
} // namespace gcs::video
