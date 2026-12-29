#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkDatagram>
#include <gcs/PositionBridge.h>
#include <limits>

namespace gcs
{
namespace
{
constexpr int packetLimit = 1024;
}
std::optional<flight::ObservationFrame> decodePosition(const QByteArray& bytes)
{
    if (bytes.size() > packetLimit)
        return {};
    const auto obj = QJsonDocument::fromJson(bytes).object();
    if (obj["version"].toInt() != 1 || obj["source"].toString() != QStringLiteral("LIVE"))
        return {};
    const auto id = obj["vehicle"].toInteger();
    const auto boot = obj["boot"].toInteger();
    const auto sequence = obj["seq"].toInteger();
    const auto utc = obj["utc_ms"].toInteger();
    const auto fix = obj["fix"].toInt(-1);
    if (id <= 0 || boot <= 0 || sequence <= 0 || utc <= 0 || fix < 0 || fix > 5)
        return {};
    flight::ObservationFrame frame;
    frame.aircraft = static_cast<flight::AircraftId>(id);
    frame.boot = static_cast<std::uint64_t>(boot);
    frame.sequence = static_cast<std::uint64_t>(sequence);
    frame.sourceTime = UtcTime{Milliseconds{utc}};
    frame.fix = static_cast<flight::Fix>(fix);
    bool malformed = false;
    auto scaled = [&](const QString& key, double divisor) -> std::optional<double> {
        const auto value = obj[key];
        if (value.isUndefined() || value.isNull())
            return {};
        const auto raw = value.toInteger(std::numeric_limits<qint64>::min());
        if (raw < std::numeric_limits<qint32>::min() || raw > std::numeric_limits<qint32>::max()) {
            malformed = true;
            return {};
        }
        return static_cast<double>(raw) / divisor;
    };
    frame.fields.latitudeDeg = scaled(QStringLiteral("lat_e7"), 1e7);
    frame.fields.longitudeDeg = scaled(QStringLiteral("lon_e7"), 1e7);
    frame.fields.altitudeMslM = scaled(QStringLiteral("msl_mm"), 1000);
    frame.relativeHomeM = scaled(QStringLiteral("home_mm"), 1000);
    frame.fields.headingDeg = scaled(QStringLiteral("heading_cdeg"), 100);
    frame.courseDeg = scaled(QStringLiteral("course_cdeg"), 100);
    frame.fields.speedMps = scaled(QStringLiteral("speed_cms"), 100);
    frame.horizontalUncertaintyM = scaled(QStringLiteral("hacc_mm"), 1000);
    frame.fields.batteryPct = scaled(QStringLiteral("battery_pct"), 1);
    if (malformed)
        return {};
    return frame;
}

PositionBridge::PositionBridge(flight::AircraftId aircraft) : store_(aircraft)
{
    timer_.setSingleShot(true);
    QObject::connect(&socket_, &QUdpSocket::readyRead, &model_, [this] {
        if (!timer_.isActive())
            timer_.start(50);
    });
    QObject::connect(&timer_, &QTimer::timeout, &model_, [this] { poll(); });
}

bool PositionBridge::listen(quint16 port)
{
    if (!socket_.bind(QHostAddress::LocalHost, port, QAbstractSocket::DontShareAddress))
        return false;
    poll();
    return true;
}

void PositionBridge::poll()
{
    using namespace std::chrono;
    for (int i = 0; i < 32 && socket_.hasPendingDatagrams(); ++i) {
        const auto packet = socket_.receiveDatagram(packetLimit + 1);
        if (packet.senderAddress() != QHostAddress::LocalHost)
            continue;
        if (auto frame = decodePosition(packet.data())) {
            const auto utc = time_point_cast<milliseconds>(system_clock::now());
            const auto issue = store_.accept(*frame, steady_clock::now(), utc);
            if (issue == flight::Issue::None || issue == flight::Issue::InvalidMeasurement)
                continue;
        }
        ++discarded_;
    }
    const auto now = steady_clock::now();
    const auto view = store_.snapshot(now);
    if (socket_.hasPendingDatagrams() || view.communication == flight::Connection::Available)
        timer_.start(50);
    if (model_.snapshot().source && view.validity == state_ && latest_ == view.received &&
        model_.snapshot().discardedResponses == discarded_)
        return;
    state_ = view.validity;
    latest_ = view.received;
    const bool newSession =
        model_.snapshot().status.sessionId != static_cast<std::uint64_t>(view.binding.session);
    if (view.current && (newSession || model_.snapshot().sample != view.current)) {
        if (newSession)
            history_.clear();
        if (history_.size() == 2000)
            history_.pop_front();
        history_.push_back(*view.current);
        model_.setTimeline({history_.size(), [this](std::size_t i) { return history_.at(i); }});
    }
    model_.publishLive(view, now, discarded_);
}
} // namespace gcs
