#include <gcs/presentation/LiveModel.h>

namespace gcs
{
namespace
{
QString elapsed(std::chrono::nanoseconds duration)
{
    const auto seconds = std::chrono::duration_cast<std::chrono::seconds>(duration).count();
    const auto pad = [](auto n) { return QString::number(n).rightJustified(2, '0'); };
    return pad(seconds / 3600) + ":" + pad(seconds / 60 % 60) + ":" + pad(seconds % 60);
}

QString captureError(video::CaptureError error)
{
    using enum video::CaptureError;
    switch (error) {
    case None:
        return {};
    case NoSource:
        return LiveModel::tr("No running source");
    case Unsupported:
        return LiveModel::tr("Unsupported recording format");
    case Unavailable:
        return LiveModel::tr("Recorder unavailable");
    case Access:
        return LiveModel::tr("Check recording folder access");
    case Space:
        return LiveModel::tr("Insufficient space or quota");
    case Busy:
        return LiveModel::tr("Recording folder in use");
    case SourceLost:
        return LiveModel::tr("Video source interrupted");
    case Timing:
        return LiveModel::tr("Invalid frame timing");
    case Overload:
        return LiveModel::tr("Writer overloaded");
    case Write:
        return LiveModel::tr("Storage write failed");
    case Finalization:
        return LiveModel::tr("File could not be finalized");
    case Validation:
        return LiveModel::tr("File failed verification");
    case Publication:
        return LiveModel::tr("File publication could not be confirmed");
    case Cancelled:
        return LiveModel::tr("Recording cancelled");
    }
    return LiveModel::tr("Recording error");
}
} // namespace

bool LiveModel::networkValid(const QString& endpoint) const
{
    return endpoint.size() <= 512 && video::valid(video::Network{endpoint.toStdString()});
}

void LiveModel::present(const video::Source& source, const video::Snapshot& state,
                        bool displayFailed, bool encodable)
{
    using enum video::Phase;
    network_ = std::holds_alternative<video::Network>(source);
    streamInfo_.clear();
    displayLost_ = displayFailed;
    running_ = state.phase == Running && !displayFailed;
    sourceFault_ = displayFailed || state.phase == Failed || state.phase == Interrupted ||
                   state.phase == Unavailable || state.phase == Unsupported;
    canRetry_ =
        !state.cleanupFailed && (sourceFault_ || state.phase == Ended || state.phase == Idle);
    if (network_)
        sourceLabel_ = running_ ? tr("Live · RTSP") : tr("RTSP");
    else if (const auto* camera = std::get_if<video::Camera>(&source))
        sourceLabel_ = (running_ ? tr("Live · Camera %1") : tr("Camera %1")).arg(camera->index);
    else if (std::holds_alternative<video::Clip>(source))
        sourceLabel_ = tr("Playback");
    else
        sourceLabel_ = tr("Test pattern");
    resolution_.clear();
    rate_.clear();
    sourceMessage_.clear();
    if (displayFailed)
        sourceMessage_ = tr("Display unavailable");
    else if (state.overdue || state.cleanupFailed)
        sourceMessage_ = tr("Video cleanup stalled");
    else if (network_ && !running_) {
        switch (state.phase) {
        case Idle:
            sourceMessage_ = tr("Disconnected");
            break;
        case Opening:
            sourceMessage_ = tr("Connecting…");
            break;
        case Reconnecting:
            sourceMessage_ = tr("Reconnecting…");
            break;
        case Stalled:
            sourceMessage_ = tr("Stale · No recent frames");
            break;
        case Interrupted:
            sourceMessage_ = tr("Feed lost");
            break;
        case Stopping:
            sourceMessage_ = tr("Stopping…");
            break;
        case Unsupported:
            sourceMessage_ = state.failure.code == video::Error::MissingPlugin
                                 ? tr("Required RTSP plugin missing")
                                 : tr("Unsupported stream");
            break;
        case Unavailable:
            sourceMessage_ = tr("RTSP source unavailable");
            break;
        default:
            sourceMessage_ = tr("Stream failed");
            break;
        }
    } else if (sourceFault_) {
        switch (state.failure.code) {
        case video::Error::SourceUnavailable:
            sourceMessage_ = std::holds_alternative<video::Camera>(source)
                                 ? tr("Camera unavailable")
                                 : tr("Video file unavailable");
            break;
        case video::Error::UnsupportedFormat:
            sourceMessage_ = tr("Unsupported video format");
            break;
        case video::Error::Timeout:
            sourceMessage_ = tr("Video input timed out");
            break;
        case video::Error::DecodeFailed:
            sourceMessage_ = tr("Could not decode video");
            break;
        case video::Error::Interrupted:
            sourceMessage_ = tr("Video source interrupted");
            break;
        case video::Error::MissingPlugin:
            sourceMessage_ = tr("Required video plugin missing");
            break;
        case video::Error::OutputUnavailable:
            sourceMessage_ = tr("Display unavailable");
            break;
        default:
            sourceMessage_ = tr("Video unavailable");
            break;
        }
    } else if (state.phase == Opening)
        sourceMessage_ = tr("Opening video…");
    else if (state.phase == Stalled)
        sourceMessage_ = tr("Waiting for video…");
    else if (state.phase == Ended)
        sourceMessage_ = tr("Playback finished");
    else if (!running_)
        sourceMessage_ = tr("Video stopped");
    if (running_ && state.latest) {
        const auto& f = state.latest->format;
        if (f.height > 0 && f.aspectHeight > 0 && f.width > 0 && f.aspectWidth > 0)
            aspect_ = static_cast<double>(f.width) * f.aspectWidth /
                      (static_cast<double>(f.height) * f.aspectHeight);
        resolution_ = tr("%1 × %2").arg(f.width).arg(f.height);
        if (f.rateDenominator > 0 && f.rateNumerator > 0)
            rate_ = tr("%1 fps").arg(static_cast<double>(f.rateNumerator) / f.rateDenominator, 0,
                                     'g', 5);
        else
            rate_ = tr("Rate unknown");
        if (network_)
            streamInfo_ = tr("H.264 · %1 · %2 · %3")
                              .arg(resolution_, rate_, QString::fromStdString(f.decoder));
        if (!encodable)
            sourceMessage_ = tr("Recording unavailable for this video format");
    }
    emit sourceChanged();
}

void LiveModel::capture(const video::CaptureState& state, bool busy)
{
    using enum video::CapturePhase;
    const auto phase = state.phase;
    QString label;
    QString notice;
    switch (phase) {
    case Idle:
        break;
    case Checking:
        label = tr("Checking");
        break;
    case Armed:
        label = tr("Armed");
        break;
    case Active:
        label = tr("REC");
        break;
    case Draining:
        label = tr("Finalizing");
        break;
    case Verifying:
        label = tr("Verifying");
        break;
    case Saved:
        notice = state.artifact.limitReached ? tr("Saved at frame limit") : tr("Recording saved");
        break;
    case Cancelled:
        notice = tr("Recording cancelled");
        break;
    case Failed:
    case Incomplete:
        break;
    }
    const auto error = captureError(state.error);
    const bool failed =
        phase == Failed || phase == Incomplete ||
        (state.error != video::CaptureError::None && state.error != video::CaptureError::Cancelled);
    if (failed)
        notice = (phase == Incomplete ? tr("Incomplete · ") : tr("Recording failed · ")) + error;
    else if (state.overdue && busy)
        notice = tr("Still finishing recording");
    else if (state.spaceWarning && busy)
        notice = tr("Recording space low");
    const auto time = elapsed(state.artifact.duration);
    if (label == recordLabel_ && time == timerText_ && busy == busy_ && notice == recordNotice_ &&
        failed == recordFailed_)
        return;
    timerText_ = time;
    recordLabel_ = label;
    recordNotice_ = notice;
    recordFailed_ = failed;
    busy_ = busy;
    recording_ = phase == Active;
    canStop_ = busy && (recording_ || phase == Checking || phase == Armed);
    emit recordingChanged();
}

void LiveModel::storage(const QString& directory, qint64 bytes, bool writerAvailable, bool low)
{
    const auto free =
        bytes < 0
            ? tr("Unknown")
            : tr("%1 GiB free").arg(static_cast<double>(bytes) / (1024 * 1024 * 1024), 0, 'f', 1);
    const auto reason = !writerAvailable ? tr("VP8 recording unavailable")
                        : bytes < 0      ? tr("Recording folder unavailable")
                        : low            ? tr("Insufficient disk space")
                                         : QString{};
    if (space_ == free && directory_ == directory && storageMessage_ == reason)
        return;
    space_ = free;
    directory_ = directory;
    storageMessage_ = reason;
    emit storageChanged();
}

} // namespace gcs
