#pragma once
#include <gcs/domain/media/Video.h>

namespace gcs::video
{
// Owner-thread state. A terminal phase is published only after backend release.
class Lifecycle final
{
public:
    [[nodiscard]] const Snapshot& state() const
    {
        return state_;
    }
    [[nodiscard]] bool active() const;
    [[nodiscard]] std::optional<Clock::time_point> deadline() const;
    void open(Clock::time_point now, bool network = false, unsigned retry = 0);
    void disconnect();
    [[nodiscard]] bool receive(Observation frame);
    void stop(Clock::time_point now, Failure reason = {});
    void check(Clock::time_point now);
    void released(Failure failure, bool cleanupFailed);
    void totals(std::uint64_t received, std::uint64_t replaced);

private:
    Snapshot state_;
    bool network_{};
    Clock::time_point started_;
    Clock::time_point stopping_;
};
} // namespace gcs::video
