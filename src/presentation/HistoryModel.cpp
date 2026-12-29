#include <gcs/contracts/MapPerformance.h>
#include <gcs/domain/GeoMath.h>
#include <gcs/presentation/HistoryModel.h>

#include <algorithm>
#include <cmath>

namespace gcs
{
namespace
{
constexpr int pageSize = 50;
constexpr QPointF outside{-1, -1};
QString coords(const FlightState& state)
{
    if (const auto& p = state.position.value())
        return QStringLiteral("%1°,  %2°")
            .arg(p->latitudeDeg, 0, 'f', 5)
            .arg(p->longitudeDeg, 0, 'f', 5);
    return state.position.validity() == Validity::Invalid
               ? HistoryModel::tr("Invalid position")
               : HistoryModel::tr("Position unavailable");
}
} // namespace

HistoryModel::HistoryModel(QObject* parent) : QObject(parent)
{
    coalesce_.setSingleShot(true);
    coalesce_.setTimerType(Qt::PreciseTimer);
    connect(&coalesce_, &QTimer::timeout, this, [this] { update(false); });
    refreshTrail_.setSingleShot(true);
    refreshTrail_.setTimerType(Qt::PreciseTimer);
    connect(&refreshTrail_, &QTimer::timeout, this, [this] { update(false); });
}

void HistoryModel::setMapProfile(int value)
{
    if (mapProfile_ == value)
        return;
    mapProfile_ = value;
    update(true);
    emit mapProfileChanged();
}

void HistoryModel::schedule()
{
    const auto& s = session_->snapshot();
    const bool valid = s.sample && s.sample->position.value().has_value();
    if (mapProfile_ < 0 || table_) {
        update(false);
        return;
    }
    const bool immediate = s.status.sessionId != sessionId_ || s.status.phase != phase_ ||
                           s.status.phase != Phase::Playing || valid != validPosition_ ||
                           s.stale() != stale_ || session_->positionState() != liveState_ ||
                           s.status.cursor.count() < position_;
    const auto interval = maps::budget(mapProfile_).markerMs;
    const auto elapsed = published_.isValid() ? published_.elapsed() : interval;
    if (immediate || elapsed >= interval) {
        update(immediate);
    } else if (!coalesce_.isActive()) {
        coalesce_.start(interval - static_cast<int>(elapsed));
    }
}

void HistoryModel::setSession(SessionModel* value)
{
    if (session_ == value)
        return;
    if (session_)
        disconnect(session_, nullptr, this, nullptr);
    session_ = value;
    if (value)
        connect(value, &SessionModel::snapshotChanged, this, &HistoryModel::schedule);
    update(true);
    emit sessionChanged();
}
void HistoryModel::setTrailEnabled(bool value)
{
    if (trailEnabled_ == value)
        return;
    trailEnabled_ = value;
    update(true);
    emit trailEnabledChanged();
}

void HistoryModel::setTable(bool value)
{
    if (table_ == value)
        return;
    table_ = value;
    update(true);
    emit tableChanged();
}

// North-up equirectangular training sheet, in logical map units.
QPointF HistoryModel::project(Position point)
{
    if (point.latitudeDeg < 11.994 || point.latitudeDeg > 12.030 || point.longitudeDeg < 76.982 ||
        point.longitudeDeg > 77.042)
        return outside;
    return {(point.longitudeDeg - 76.982) * 20000, (12.030 - point.latitudeDeg) * 20000};
}

void HistoryModel::update(bool force)
{
    const Snapshot empty{};
    const auto& s = session_ ? session_->snapshot() : empty;
    const auto next = static_cast<int>(s.status.cursor.count());
    const bool transition = force || phase_ != s.status.phase || sessionId_ != s.status.sessionId;
    const bool live = s.source && s.source->kind == SourceKind::Live;
    if ((table_ || mapProfile_ < 0) && !live && !transition &&
        (table_ || (next >= position_ && next - position_ < 150)))
        return;
    const auto trailInterval = maps::budget(mapProfile_).trailMs;
    const auto trailAge = trailUpdated_.isValid() ? trailUpdated_.elapsed() : trailInterval;
    const bool rebuild = transition || mapProfile_ < 0 || !s.sample || !trailUpdated_.isValid() ||
                         trailUpdated_.elapsed() >= maps::budget(mapProfile_).trailMs;
    coalesce_.stop();
    published_.start();
    validPosition_ = s.sample && s.sample->position.value().has_value();
    stale_ = s.stale();
    liveState_ = session_ ? session_->positionState() : QString{};
    heading_ = s.sample && !stale_ ? s.sample->headingDeg.value().value_or(-1.) : -1.;
    phase_ = s.status.phase;
    sessionId_ = s.status.sessionId;
    position_ = next;
    duration_ = s.source ? static_cast<int>(s.source->duration.count()) : 0;
    if (rebuild) {
        refreshTrail_.stop();
        paths_.clear();
        geoPaths_.clear();
        trailUpdated_.start();
    }
    geoMarker_.clear();
    coordinate_.clear();
    marker_ = outside;
    message_ = tr("Start telemetry to inspect positions");
    if (table_) {
        if (!live && session_ && s.sample && session_->timeline().at) {
            pages_ = (static_cast<int>(session_->timeline().size) + pageSize - 1) / pageSize;
            showPage(std::min(pages_ - 1, static_cast<int>(s.sample->sequence) / pageSize));
            return;
        }
        rows_.clear();
        page_ = pages_ = 0;
    } else if (s.sample) {
        coordinate_ = coords(*s.sample);
        message_ = s.stale() ? tr("Stale sample") : coordinate_;
        if (s.sample->position.value() && !s.stale()) {
            const auto p = *s.sample->position.value();
            if (geo::mercatorContains(p.latitudeDeg))
                geoMarker_ = QPointF(p.longitudeDeg, p.latitudeDeg);
            marker_ = project(p);
            message_ = marker_ == outside ? tr("Outside map coverage")
                                          : tr("Position at %1 ms").arg(position_);
        }
        if (trailEnabled_) {
            if (rebuild)
                draw(*s.sample);
            else if (!refreshTrail_.isActive())
                refreshTrail_.start(trailInterval - static_cast<int>(trailAge));
        }
    }
    if (live && !table_) {
        message_ = session_->positionState();
        if (!s.sample || !s.sample->position.value())
            coordinate_ = session_->lastKnown();
    }
    emit changed();
}

void HistoryModel::draw(const FlightState& sample)
{
    const auto& timeline = session_->timeline();
    const auto& source = session_->snapshot().source;
    const bool live = source && source->kind == SourceKind::Live;
    if (!timeline.at || (!live && sample.sequence >= timeline.size))
        return;
    const auto end = live ? timeline.size : static_cast<std::size_t>(sample.sequence) + 1;
    const auto first = end > 2000 ? end - 2000 : 0;
    const auto stride = mapProfile_ < 0 ? 1U : maps::budget(mapProfile_).trailStride;
    const auto simplified = [stride](const QVariantList& points) {
        if (stride <= 1 || points.size() <= 2)
            return points;
        QVariantList result;
        for (qsizetype i = 0; i < points.size() - 1; i += static_cast<qsizetype>(stride))
            result.append(points.at(i));
        result.append(points.last());
        return result;
    };
    QVariantList geoSegment;
    const auto flushGeo = [&] {
        if (geoSegment.size() >= 2)
            geoPaths_.append(QVariant(simplified(geoSegment)));
        geoSegment.clear();
    };
    QVariantList segment;
    auto flush = [&] {
        if (segment.size() >= 2)
            paths_.append(QVariant(simplified(segment)));
        segment.clear();
    };
    Milliseconds last{-1};
    QPointF previous = outside;
    for (auto i = first; i < end; ++i) {
        const auto row = timeline.at(i);
        if (row.time.count() < position_ - 120000 || row.time.count() > position_ ||
            row.time == last)
            continue;
        const auto point = row.position.value() ? project(*row.position.value()) : outside;
        // A seed wrap in the fixture is a discontinuity, not travel across the sheet.
        if (point == outside || row.time - last > staleAfter ||
            (previous != outside &&
             std::hypot(point.x() - previous.x(), point.y() - previous.y()) > 200))
            flush();
        const auto& location = row.position.value();
        if (!location || !geo::mercatorContains(location->latitudeDeg)) {
            flushGeo();
        } else {
            const QPointF current(location->longitudeDeg, location->latitudeDeg);
            if (!geoSegment.empty()) {
                const QPointF previousGeo = geoSegment.last().toPointF();
                const double dx =
                    geo::nearestLongitude(current.x(), previousGeo.x()) - previousGeo.x();
                if (row.time - last > staleAfter ||
                    std::hypot(dx, current.y() - previousGeo.y()) > 0.01)
                    flushGeo();
            }
            geoSegment.append(current);
        }
        last = row.time;
        previous = point;
        if (point != outside)
            segment.append(point);
    }
    flush();
    flushGeo();
}

void HistoryModel::showPage(int index)
{
    if (!table_ || !session_ || index < 0 || index >= pages_)
        return;
    const auto& timeline = session_->timeline();
    rows_.clear();
    page_ = index;
    const auto start = static_cast<std::size_t>(index) * pageSize;
    for (auto i = start; i < std::min(start + pageSize, timeline.size); ++i) {
        const auto row = timeline.at(i);
        rows_.append(QVariantMap{{"time", static_cast<int>(row.time.count())},
                                 {"position", coords(row)},
                                 {"sequence", QString::number(row.sequence)}});
    }
    emit changed();
}

void HistoryModel::locate(int timeMs)
{
    if (!session_ || !table_ || !pages_)
        return;
    const auto& timeline = session_->timeline();
    std::size_t low = 0, high = timeline.size;
    while (low < high) {
        const auto mid = low + (high - low) / 2;
        if (timeline.at(mid).time.count() < timeMs)
            low = mid + 1;
        else
            high = mid;
    }
    showPage(static_cast<int>(std::min(low, timeline.size - 1)) / pageSize);
}

void HistoryModel::review(int index)
{
    if (!session_ || index < 0 || index >= rows_.size() ||
        sessionId_ != session_->snapshot().status.sessionId)
        return;
    emit session_->reviewRequested(rows_.at(index).toMap().value("time").toInt());
}
} // namespace gcs
