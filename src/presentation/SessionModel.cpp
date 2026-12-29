#include <gcs/presentation/SessionModel.h>

#include <QtCore/QThread>

namespace gcs
{
namespace
{
QString validity(Validity value)
{
    switch (value) {
    case Validity::Valid:
        return QStringLiteral("valid");
    case Validity::Invalid:
        return QStringLiteral("invalid");
    case Validity::Missing:
        return QStringLiteral("missing");
    }
    Q_UNREACHABLE();
}

void addField(QVariantMap& target, const QString& key, const Reading<double>& reading)
{
    target.insert(key + QStringLiteral("Validity"), validity(reading.validity()));
    if (reading.value()) {
        target.insert(key, *reading.value());
    }
}

QString healthName(Health value)
{
    switch (value) {
    case Health::Unknown:
        return QStringLiteral("unknown");
    case Health::Healthy:
        return QStringLiteral("healthy");
    case Health::Degraded:
        return QStringLiteral("degraded");
    case Health::Failed:
        return QStringLiteral("failed");
    }
    Q_UNREACHABLE();
}
} // namespace

QString SessionModel::errorText() const
{
    if (!snapshot_.fault) {
        return {};
    }
    switch (snapshot_.fault->code) {
    case Error::None:
        return {};
    case Error::IllegalState:
        return tr("Command unavailable in this state");
    case Error::OutOfRange:
        return tr("Time outside session");
    case Error::Cancelled:
        return tr("Operation cancelled");
    case Error::Interrupted:
        return tr("Playback interrupted");
    case Error::Timeout:
        return tr("Source timed out");
    case Error::SourceFailure:
        return tr("Source failed");
    case Error::InvalidHeader:
        return tr("Invalid CSV header");
    case Error::InvalidRow:
        return tr("Expected seven CSV fields");
    case Error::InvalidNumber:
        return tr("Malformed numeric field");
    case Error::InvalidValue:
        return tr("Invalid observation value");
    case Error::InvalidTime:
        return tr("Invalid or non-increasing time");
    case Error::EmptyRecording:
        return tr("Empty recording");
    case Error::Capacity:
        return tr("Recording limit exceeded");
    case Error::FileAccess:
        return tr("Local file unavailable or unsupported");
    case Error::InvalidResponse:
        return tr("Inconsistent source response");
    }
    Q_UNREACHABLE();
}

QString SessionModel::phase() const
{
    if (snapshot_.source && snapshot_.source->kind == SourceKind::Live)
        return QStringLiteral("live");
    switch (snapshot_.status.phase) {
    case Phase::Idle:
        return QStringLiteral("idle");
    case Phase::Loading:
        return QStringLiteral("loading");
    case Phase::Paused:
        return QStringLiteral("paused");
    case Phase::Playing:
        return QStringLiteral("playing");
    case Phase::Seeking:
        return QStringLiteral("seeking");
    case Phase::Ended:
        return QStringLiteral("ended");
    case Phase::Failed:
        return QStringLiteral("failed");
    case Phase::Stopping:
        return QStringLiteral("stopping");
    }
    Q_UNREACHABLE();
}

QVariantMap SessionModel::flight() const
{
    if (!snapshot_.sample) {
        return {};
    }
    const auto& sample = *snapshot_.sample;
    QVariantMap result;
    result.insert(QStringLiteral("sequence"), QString::number(sample.sequence));
    result.insert(QStringLiteral("timeMs"), static_cast<qint64>(sample.time.count()));
    result.insert(QStringLiteral("ageMs"), static_cast<qint64>(snapshot_.age()->count()));
    result.insert(QStringLiteral("positionValidity"), validity(sample.position.validity()));
    if (const auto& p = sample.position.value()) {
        result.insert(QStringLiteral("latitudeDeg"), p->latitudeDeg);
        result.insert(QStringLiteral("longitudeDeg"), p->longitudeDeg);
    }
    addField(result, QStringLiteral("altitudeMslM"), sample.altitudeMslM);
    addField(result, QStringLiteral("speedMps"), sample.speedMps);
    addField(result, QStringLiteral("headingDeg"), sample.headingDeg);
    addField(result, QStringLiteral("batteryPct"), sample.batteryPct);
    return result;
}

QVariantMap SessionModel::status() const
{
    QVariantMap result;
    result.insert(QStringLiteral("sessionId"), QString::number(snapshot_.status.sessionId));
    result.insert(QStringLiteral("generation"), QString::number(snapshot_.status.generation));
    result.insert(QStringLiteral("revision"), QString::number(snapshot_.status.revision));
    result.insert(QStringLiteral("discarded"), QString::number(snapshot_.discardedResponses));
    result.insert(QStringLiteral("sourceHealth"), healthName(snapshot_.sourceHealth.status));
    result.insert(QStringLiteral("diagnosticsFailureSimulated"),
                  snapshot_.simulatedFailure == Subsystem::Diagnostics);
    if (const auto& info = snapshot_.source) {
        result.insert(QStringLiteral("kind"),
                      info->kind == SourceKind::Live         ? QStringLiteral("live")
                      : info->kind == SourceKind::Simulation ? QStringLiteral("simulation")
                                                             : QStringLiteral("recording"));
        result.insert(QStringLiteral("durationMs"), static_cast<qint64>(info->duration.count()));
        result.insert(QStringLiteral("version"), info->version);
        for (const auto& scenario : scenarios) {
            if (info->scenario == scenario.id) {
                result.insert(QStringLiteral("scenario"),
                              QString::fromLatin1(scenario.name.data()));
                break;
            }
        }
        if (info->seed) {
            result.insert(QStringLiteral("seed"), *info->seed);
        }
    }
    if (snapshot_.fault) {
        result.insert(QStringLiteral("error"), static_cast<int>(snapshot_.fault->code));
        result.insert(QStringLiteral("line"), static_cast<qulonglong>(snapshot_.fault->line));
    }
    return result;
}

QStringList SessionModel::health() const
{
    const auto age = snapshot_.age();
    const auto position =
        snapshot_.sample ? validity(snapshot_.sample->position.validity()) : QString{};
    const auto diagnostics =
        snapshot_.simulatedFailure == Subsystem::Diagnostics ? tr("Simulated failure") : QString{};
    const auto charge = battery();
    return {sourceLabel(),
            snapshot_.fault ? errorText() : healthName(snapshot_.sourceHealth.status),
            age ? tr("%1 ms").arg(age->count()) : QString{},
            QString::number(snapshot_.discardedResponses),
            positionState().isEmpty() ? position : positionState(),
            diagnostics,
            charge.isEmpty() || charge == tr("Invalid") ? charge : charge + " %"};
}

QString SessionModel::positionState() const
{
    using flight::PositionState;
    if (phase() != QStringLiteral("live"))
        return {};
    switch (vehicle_.validity) {
    case PositionState::NoData:
        return tr("NO DATA");
    case PositionState::Valid:
        return tr("VALID");
    case PositionState::Degraded:
        return tr("DEGRADED");
    case PositionState::Stale:
        return tr("STALE");
    case PositionState::Lost:
        return tr("LOST");
    }
    Q_UNREACHABLE();
}

QString SessionModel::lastKnown() const
{
    if (const auto& p = vehicle_.lastKnown)
        return tr("Last known · %1°, %2°")
            .arg(p->latitudeDeg, 0, 'f', 5)
            .arg(p->longitudeDeg, 0, 'f', 5);
    return {};
}

void SessionModel::publishLive(const flight::VehiclePosition& view, MonotonicTime now,
                               std::uint64_t discarded)
{
    Q_ASSERT(thread() == QThread::currentThread());
    vehicle_ = view;
    Snapshot next;
    next.source = SourceInfo{SourceKind::Live, {}, 1, {}, {}};
    next.status.phase = Phase::Playing;
    next.status.sessionId = static_cast<std::uint64_t>(view.binding.session);
    next.status.revision = snapshot_.status.revision + 1;
    next.discardedResponses = discarded;
    next.sample = view.current;
    if (next.sample)
        next.status.cursor =
            next.sample->time + std::chrono::duration_cast<Milliseconds>(now - view.captured);
    next.sourceHealth.status = view.communication == flight::Connection::Interrupted
                                   ? Health::Failed
                               : view.validity == flight::PositionState::Valid  ? Health::Healthy
                               : view.validity == flight::PositionState::NoData ? Health::Unknown
                                                                                : Health::Degraded;
    publish(next);
}

void SessionModel::publish(const Snapshot& next)
{
    Q_ASSERT(thread() == QThread::currentThread());
    if (next.status.revision <= snapshot_.status.revision) {
        return;
    }
    const bool changed = next.status.phase != snapshot_.status.phase;
    const bool sourceChangedNow = next.source != snapshot_.source;
    const bool newReadings = next.sample != snapshot_.sample || next.stale() != snapshot_.stale();
    const bool newSecond = next.status.cursor.count() / 1000 != cursorMs() / 1000;
    // The banner depends on the highest-priority condition and any fault detail.
    // Keep ordinary sample revisions from waking its QML bindings.
    const auto nextNotice = noticeFor(next);
    const bool newNotice = nextNotice != notice_ || next.fault != snapshot_.fault;
    const bool updateHealth =
        (newReadings && next.source && next.source->kind == SourceKind::Live) ||
        next.sourceHealth.status != snapshot_.sourceHealth.status || changed || newNotice ||
        sourceChangedNow || next.status.cursor.count() / 500 != cursorMs() / 500 ||
        next.discardedResponses != snapshot_.discardedResponses;
    notice_ = nextNotice;
    snapshot_ = next;
    if (newNotice) {
        emit noticeChanged();
    }
    if (sourceChangedNow) {
        emit sourceChanged();
    }
    if (newReadings) {
        emit readingsChanged();
    }
    if (newSecond) {
        emit elapsedChanged();
    }
    if (changed) {
        emit phaseChanged();
    }
    if (updateHealth)
        emit healthChanged();
    emit snapshotChanged();
}

} // namespace gcs
