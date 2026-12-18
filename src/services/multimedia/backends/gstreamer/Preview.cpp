#include "Frame.h"
#include "Pipeline.h"
#include <algorithm>
#include <gst/app/gstappsink.h>

namespace gcs::video
{
Preview Pipeline::preview(const Clip& clip)
{
    Preview result;
    result.error = source_.open(clip);
    if (result.error != Error::None)
        return result;
    result.error = build(clip);
    if (result.error != Error::None)
        return result;

    // PAUSED yields one preroll without running a second playback clock. Keep
    // only a small, aspect-correct copy after releasing the decoder surface.
    result.error = Error::DecodeFailed;
    if (gst_element_set_state(graph_, GST_STATE_PAUSED) != GST_STATE_CHANGE_FAILURE) {
        auto* sample = gst_app_sink_try_pull_preroll(GST_APP_SINK(sink_), GST_SECOND);
        if (sample) {
            const bool webm = source_.input() == Input::WebM;
            FrameReader reader;
            result.error = reader.submitSample(
                sample, webm ? "vp8dec" : "openh264dec",
                [&](const Observation& frame, const QImage& image) {
                    const auto& f = frame.format;
                    result.width = f.width;
                    result.height = f.height;
                    result.codec = webm ? QStringLiteral("VP8") : QStringLiteral("H.264");
                    const auto aspect = static_cast<double>(f.width) * f.aspectWidth /
                                        (static_cast<double>(f.height) * f.aspectHeight);
                    const auto w = std::max(1, qRound(std::min(384.0, 216 * aspect)));
                    const auto h = std::max(1, qRound(std::min(216.0, 384 / aspect)));
                    result.image =
                        image.scaled(w, h, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
                    if (result.image.constBits() == image.constBits())
                        result.image.detach();
                });
            gst_sample_unref(sample);
            gint64 length{};
            if (gst_element_query_duration(graph_, GST_FORMAT_TIME, &length) && length > 0)
                result.duration =
                    std::chrono::ceil<std::chrono::milliseconds>(std::chrono::nanoseconds(length));
        }
    }
    if (gst_element_set_state(graph_, GST_STATE_NULL) != GST_STATE_CHANGE_SUCCESS ||
        !source_.unchanged())
        result.error = Error::Interrupted;
    if (result.error != Error::None)
        result.image = {};
    return result;
}
} // namespace gcs::video
