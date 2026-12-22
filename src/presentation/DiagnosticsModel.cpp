#include <algorithm>
#include <cmath>
#include <gcs/presentation/DiagnosticsModel.h>

namespace gcs
{
namespace
{
QString format(const QJsonValue& value, const QString& unit = {}, int digits = 0,
               double divisor = 1)
{
    return value.isDouble() ? QString::number(value.toDouble() / divisor, 'f', digits) + unit
                            : QStringLiteral("—");
}

QVariantMap plot(const QJsonArray& samples, const QString& key, int floor)
{
    double peak = floor;
    for (const auto& item : samples)
        peak = std::max(peak, item[key].toDouble());
    peak = std::ceil(peak / 10) * 10;
    QVariantList bars;
    for (const auto& item : samples)
        bars.append(item[key].toDouble(-1) / peak);
    return {{"bars", bars},
            {"peak", QString::number(peak)},
            {"value", format(samples.last()[key], {}, 1)}};
}

QVariantMap timing(const QString& label, const QJsonValue& data)
{
    return {{"name", label},
            {"n", format(data["n"])},
            {"median", format(data["p50"], {}, 2)},
            {"high", format(data["p95"], {}, 2)},
            {"tail", format(data["p99"], {}, 2)}};
}
QVariantMap row(const QString& label, const QString& value)
{
    return {{"name", label}, {"value", value.isEmpty() ? QStringLiteral("—") : value}};
}
} // namespace

void DiagnosticsModel::status(bool active, int interval, bool collecting)
{
    active_ = active;
    interval_ = interval;
    collecting_ = collecting;
    emit statusChanged();
}

void DiagnosticsModel::saved(bool exporting, const QString& path, const QString& error)
{
    exporting_ = exporting;
    path_ = path;
    error_ = error;
    emit exportChanged();
}

void DiagnosticsModel::log(const QJsonArray& entries)
{
    events_.clear();
    for (const auto& value : entries) {
        auto item = value.toObject().toVariantMap();
        item.insert("time", format(value.toObject()["atMs"], " s", 2, 1000));
        events_.prepend(item);
    }
    emit eventsChanged();
}

void DiagnosticsModel::publish(const QJsonArray& samples, const QJsonObject& environment)
{
    if (samples.isEmpty()) {
        reading_.clear();
        emit updated();
        return;
    }
    const auto s = samples.last().toObject();
    const auto f = s["format"].toObject();
    const auto decoder = f["decoder"].toString();
    const auto hw = f["hardwareDecodeUsed"];
    const auto usage = decoder == "raw"              ? tr("Raw • no decoder")
                       : hw.isBool() && !hw.toBool() ? tr("Software • %1").arg(decoder)
                                                     : tr("Unverified");
    const QVariantList timings{timing(tr("UI swap interval"), s["swapIntervalMs"]),
                               timing(tr("Sink → GUI submit"), s["sinkToSubmitMs"]),
                               timing(tr("Press → swap ≈"), s["pressToSwapMs"])};
    const QVariantList overview{
        row(tr("Source • nominal"), format(f["nominalFps"], " fps", 2)),
        row(tr("Inbox arrival"), format(s["receivedFps"], " fps", 1)),
        row(tr("Inbox replaced"), format(s["previewReplaced"])),
        row(tr("Process RSS"), format(s["rssKiB"], " MiB", 1, 1024)),
        row(tr("Device GPU"), format(s["gpuDevicePercent"], " %")),
        row(tr("Process writes"), format(s["processWriteBytesPerSec"], " KiB/s", 1, 1024)),
        row(tr("Volume free"), format(s["freeBytes"], " GiB", 2, 1073741824)),
        row(tr("Recorder peak"), format(s["recordQueuePeakBytes"], " MiB", 2, 1048576))};
    const QVariantList details{
        row(tr("Engine"), environment["backend"].toString()),
        row(tr("Qt scene graph"), environment["renderer"].toString()),
        row(tr("Decode path"), usage),
        row(tr("HW decoder factories¹"), format(environment["hardwareFactories"])),
        row(tr("Hardware path"), tr("Unsupported by adapter")),
        row(tr("Active tracers"), environment["tracers"].toString()),
        row(tr("Frame layout"), f["layout"].toString() + "  " + format(f["strideBytes"], " B/row")),
        row(tr("Inbox / delivered"), format(s["received"]) + " / " + format(s["delivered"])),
        row(tr("Video / all swaps"), format(s["videoSwaps"]) + " / " + format(s["windowSwaps"])),
        row(tr("Decoder drops"), tr("Unavailable")),
        row(tr("Missed hooks"), format(s["missedHooks"])),
        row(tr("Coalesced presses"), format(s["coalescedPresses"])),
        row(tr("Process threads"), format(s["threads"])),
        row(tr("Recording"),
            s["recorder"].toString() + " • " + format(s["recordDurationMs"], " s", 2, 1000)),
        row(tr("Accepted frames"), format(s["recordFrames"])),
        row(tr("Published size"), format(s["publishedBytes"], " MiB", 2, 1048576)),
        row(tr("Local arrival age"), format(s["lastArrivalAgeMs"], " ms", 1)),
        row(tr("Build"),
            environment["build"].toString() + " • Qt " + environment["qt"].toString())};
    reading_ = {{"timings", timings},
                {"overview", overview},
                {"details", details},
                {"fps", plot(samples, "presentedFpsEstimate", 30)},
                {"cpu", plot(samples, "cpuCorePercent", 100)},
                {"count", samples.size()},
                {"time", format(s["atMs"], " s", 1, 1000)},
                {"session", format(s["session"])}};
    emit updated();
}
} // namespace gcs
