#pragma once

#include "sources/LocalSource.h"
#include <gcs/media/Backend.h>
#include <gst/gst.h>

#include <atomic>

namespace gcs::video
{
// A graph is single-use. Only GStreamer pad and sample callbacks run off the graph owner.
class Pipeline final
{
public:
    explicit Pipeline(const Submit& submit);
    ~Pipeline();
    [[nodiscard]] Preview preview(const Clip& clip);
    Pipeline(const Pipeline&) = delete;
    Pipeline& operator=(const Pipeline&) = delete;
    [[nodiscard]] Result execute(const Source& source, const std::stop_token& token,
                                 const LossHandler& lost);

private:
    [[nodiscard]] GstElement* add(const char* factory);
    [[nodiscard]] Error build(const Source& source);
    [[nodiscard]] Failure watch(const std::stop_token& token);
    static void linkVideo(GstElement*, GstPad* pad, gpointer data);

    struct Callbacks;
    using SharedCallbacks = std::shared_ptr<Callbacks>;
    SharedCallbacks callbacks_;
    std::shared_ptr<struct Rtsp> network_;
    LocalSource source_;
    GstElement* graph_{};
    GstElement* sink_{}; // Borrowed from the graph.
    std::chrono::milliseconds offset_{};
};
} // namespace gcs::video
