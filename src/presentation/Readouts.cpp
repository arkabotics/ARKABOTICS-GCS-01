#include <gcs/presentation/SessionModel.h>

#include <cmath>

namespace gcs
{
namespace
{
using Field = Reading<double> FlightState::*;

QString metric(const Snapshot& snapshot, Field field, int decimals)
{
    // The strip shows current readings only. Keep the observation and age in
    // the raw projection for details without implying that stale data is live.
    if (!snapshot.sample || snapshot.stale()) {
        return {};
    }
    const auto& reading = *snapshot.sample.*field;
    if (reading.validity() == Validity::Invalid) {
        return SessionModel::tr("Invalid");
    }
    if (!reading.value()) {
        return {};
    }
    const auto value = *reading.value();
    if (field == &FlightState::headingDeg) {
        return QStringLiteral("%1").arg(static_cast<int>(std::round(value)) % 360, 3, 10,
                                        QChar('0'));
    }
    return QString::number(value, std::abs(value) >= 100000 ? 'e' : 'f', decimals);
}
} // namespace

QString SessionModel::altitude() const
{
    return metric(snapshot_, &FlightState::altitudeMslM, 1);
}

QString SessionModel::speed() const
{
    return metric(snapshot_, &FlightState::speedMps, 1);
}

QString SessionModel::heading() const
{
    return metric(snapshot_, &FlightState::headingDeg, 0);
}

QString SessionModel::battery() const
{
    return metric(snapshot_, &FlightState::batteryPct, 0);
}

QString SessionModel::elapsedText() const
{
    const auto seconds = cursorMs() / 1000;
    return QStringLiteral("%1:%2")
        .arg(seconds / 60, 2, 10, QChar('0'))
        .arg(seconds % 60, 2, 10, QChar('0'));
}

QString SessionModel::sourceLabel() const
{
    if (!snapshot_.source) {
        return tr("Offline");
    }
    if (snapshot_.source->kind == SourceKind::Live)
        return tr("LIVE · %1").arg(static_cast<qulonglong>(vehicle_.binding.aircraft));
    return snapshot_.source->kind == SourceKind::Simulation ? tr("Simulation") : tr("Replay");
}

QString SessionModel::sourceDetails() const
{
    if (!snapshot_.source) {
        return tr("No source loaded");
    }
    const auto& info = *snapshot_.source;
    if (info.kind == SourceKind::Live)
        return tr("%1 · SBC bridge v1").arg(sourceLabel());
    if (info.scenario && info.seed) {
        for (const auto& scenario : scenarios) {
            if (info.kind == SourceKind::Live)
                return tr("%1 · SBC bridge v1").arg(sourceLabel());
            if (info.scenario == scenario.id) {
                return tr("Simulation v%1 · %2 · Seed %3")
                    .arg(info.version)
                    .arg(QString::fromLatin1(scenario.name.data()))
                    .arg(*info.seed);
            }
        }
    }
    return tr("Local recording v%1").arg(info.version);
}

SessionModel::Notice SessionModel::noticeFor(const Snapshot& snapshot)
{
    if (snapshot.source && snapshot.source->kind == SourceKind::Live)
        return Notice::None;
    if (snapshot.fault) {
        return Notice::Fault;
    }
    if (snapshot.stale()) {
        return Notice::Stale;
    }
    if (snapshot.sample && hasInvalidField(*snapshot.sample)) {
        return Notice::Invalid;
    }
    if (snapshot.simulatedFailure == Subsystem::Diagnostics) {
        return Notice::Diagnostics;
    }
    return snapshot.sourceHealth.status == Health::Degraded ? Notice::Delayed : Notice::None;
}

QString SessionModel::notice() const
{
    switch (notice_) {
    case Notice::None:
        return {};
    case Notice::Fault:
        if (snapshot_.fault->line != 0) {
            return tr("%1 at line %2").arg(errorText()).arg(snapshot_.fault->line);
        }
        return errorText();
    case Notice::Stale:
        return tr("Stale data · Waiting for a fresh sample");
    case Notice::Invalid:
        return tr("Some readings are invalid");
    case Notice::Diagnostics:
        return tr("Simulated diagnostics failure");
    case Notice::Delayed:
        return tr("Source delayed");
    }
    Q_UNREACHABLE();
}

} // namespace gcs
