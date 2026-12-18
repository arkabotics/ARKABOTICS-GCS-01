#include <gcs/diagnostics/Report.h>

namespace gcs::diag
{
namespace
{
QJsonValue number(std::optional<Count> n)
{
    return n ? QJsonValue(static_cast<qint64>(*n)) : QJsonValue::Null;
}
QJsonValue scaled(std::optional<double> value, double multiplier = 1)
{
    return value ? QJsonValue(*value * multiplier) : QJsonValue::Null;
}
QJsonObject timing(const Window& series, Time now)
{
    const auto stats = series.summarize(now);
    return {{"n", int(stats.count)},
            {"p50", stats.count ? QJsonValue(stats.p50) : QJsonValue::Null},
            {"p95", stats.count ? QJsonValue(stats.p95) : QJsonValue::Null},
            {"p99", stats.count ? QJsonValue(stats.p99) : QJsonValue::Null}};
}

QJsonObject format(const video::Snapshot& state)
{
    if (!state.latest)
        return {};
    const auto& f = state.latest->format;
    QJsonValue acceleration;
    if (f.hardwareDecodeUsed)
        acceleration = *f.hardwareDecodeUsed;
    return {
        {"width", f.width},
        {"height", f.height},
        {"layout", QString::fromStdString(f.layout)},
        {"strideBytes", f.strideBytes},
        {"decoder", QString::fromStdString(f.decoder)},
        {"hardwareDecodeUsed", acceleration},
        {"nominalFps", f.rateDenominator > 0 && f.rateNumerator > 0
                           ? QJsonValue(static_cast<double>(f.rateNumerator) / f.rateDenominator)
                           : QJsonValue::Null}};
}
} // namespace

void Report::event(Time now, Count session, const QString& component, const QString& phase,
                   const QString& error)
{
    if (events_.size() == maxEvents) {
        events_.removeFirst();
        ++expiredEvents_;
    }
    events_.append(QJsonObject{{"atMs", milliseconds(now - origin_)},
                               {"session", number(session)},
                               {"component", component},
                               {"phase", phase},
                               {"error", error}});
}

void Report::sample(Time now, const Resources& host, const video::Snapshot& source,
                    const video::CaptureState& recording, const Window& processing,
                    const RenderStats& render, bool visible, const QString& input)
{
    std::optional<double> cpu, writes, arrival, presented;
    if (previous_) {
        const auto& last = *previous_;
        const auto dt = host.at - last.host.at;
        cpu = rate(last.host.cpuNs, host.cpuNs, dt);
        writes = rate(last.host.writeBytes, host.writeBytes, dt);
        if (source.id == last.session) {
            arrival = rate(last.received, source.received, now - last.at);
            if (visible && last.visible && last.missed == render.missed)
                presented = rate(last.videoSwaps, render.videoSwaps, now - last.at);
        }
    }
    previous_ =
        Baseline{now, host, source.id, source.received, render.videoSwaps, render.missed, visible};
    const auto& file = recording.artifact;
    const QJsonObject point{
        {"atMs", milliseconds(now - origin_)},
        {"probeAtMs", milliseconds(host.at - origin_)},
        {"input", input},
        {"session", number(source.id)},
        {"sourceState", video::name(source.phase)},
        {"sourceError", video::name(source.failure.code)},
        {"format", format(source)},
        {"lastArrivalAgeMs",
         source.latest ? QJsonValue(milliseconds(now - source.latest->arrival)) : QJsonValue::Null},
        {"previewVisible", visible},
        {"received", number(source.received)},
        {"delivered", number(source.delivered)},
        {"previewReplaced", number(source.replaced)},
        {"decoderDrops", QJsonValue::Null},
        {"receivedFps", scaled(arrival)},
        {"presentedFpsEstimate", scaled(presented)},
        {"videoSwaps", number(render.videoSwaps)},
        {"windowSwaps", number(render.swaps)},
        {"missedHooks", number(render.missed)},
        {"coalescedPresses", number(render.coalesced)},
        {"swapIntervalMs", timing(render.intervals, now)},
        {"sinkToSubmitMs", timing(processing, now)},
        {"pressToSwapMs", timing(render.responses, now)},
        {"cpuCorePercent", scaled(cpu, 1e-7)},
        {"rssKiB", number(host.residentKiB)},
        {"threads", number(host.threads)},
        {"gpuDevicePercent", number(host.gpuPercent)},
        {"processWriteBytesPerSec", scaled(writes)},
        {"freeBytes", number(host.freeBytes)},
        {"recorder", video::name(recording.phase)},
        {"recordError", video::name(recording.error)},
        {"recordDurationMs", milliseconds(file.duration)},
        {"recordFrames", number(file.frames)},
        {"recordSession", number(file.sessionId)},
        {"recordQueuePeakBytes", number(recording.peakQueueBytes)},
        {"publishedBytes",
         recording.phase == video::CapturePhase::Saved ? number(file.bytes) : QJsonValue::Null}};
    if (samples_.size() == maxPoints) {
        samples_.removeFirst();
        ++expiredSamples_;
    }
    samples_.append(point);
}

QJsonObject Report::document(const QJsonObject& environment) const
{
    return {
        {"schema", "arkabotics.engineering/1"},
        {"environment", environment},
        {"clock", "steady, milliseconds since start of collection"},
        {"timing", "Nearest rank, last 60 s and at most 2048 observations per series per session"},
        {"boundaries",
         QJsonObject{
             {"swapIntervalMs", "Adjacent Qt frameSwapped callbacks, including idle gaps"},
             {"sinkToSubmitMs", "Sample reader entry after appsink pull to GUI surface submission"},
             {"lastArrivalAgeMs", "Last delivered sample reader entry to summary, includes stalls"},
             {"pressToSwapMs",
              "Window press dispatch to swap following synchronization, response proxy"},
             {"presentedFpsEstimate",
              "Swaps with a new preview texture per second, scanout unknown"},
             {"receivedFps", "Inbox arrivals observed at GUI drain per second"},
             {"previewReplaced",
              "Superseded inbox frames since source open, excludes decoder drops"},
             {"cpuCorePercent", "Process CPU time / wall time, 100 percent per core"},
             {"processWriteBytesPerSec",
              "Process Linux write_bytes delta / wall time, includes all files"},
             {"gpuDevicePercent", "Single DRM render device busy percentage, device-wide"},
             {"recordDurationMs", "Accepted media timeline of current or last attempt"},
             {"missing", "null or absent field means unavailable or insufficient samples"}}},
        {"expiredSamples", number(expiredSamples_)},
        {"expiredEvents", number(expiredEvents_)},
        {"samples", samples_},
        {"events", events_}};
}
} // namespace gcs::diag
