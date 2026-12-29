#pragma once
#include <QTimer>
#include <QUdpSocket>
#include <deque>
#include <gcs/application/VehicleStateStore.h>
#include <gcs/presentation/SessionModel.h>

namespace gcs
{
std::optional<flight::ObservationFrame> decodePosition(const QByteArray& bytes);

// GUI-thread polling bounds both packet work and UI publication per turn.
class PositionBridge final
{
public:
    explicit PositionBridge(flight::AircraftId aircraft);
    bool listen(quint16 port);
    quint16 port() const
    {
        return socket_.localPort();
    }
    SessionModel& model()
    {
        return model_;
    }

private:
    void poll();
    flight::VehicleStateStore store_;
    SessionModel model_;
    QUdpSocket socket_;
    QTimer timer_;
    std::deque<FlightState> history_;
    flight::PositionState state_ = flight::PositionState::NoData;
    MonotonicTime latest_{};
    std::uint64_t discarded_{};
};
} // namespace gcs
