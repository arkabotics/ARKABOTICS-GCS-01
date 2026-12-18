#pragma once

#include <gcs/contracts/Source.h>

namespace gcs
{

struct Request {
    std::uint64_t sessionId;
    std::uint64_t generation;
    std::uint64_t id;
    Milliseconds cursor;
    bool operator==(const Request&) const = default;
};

// Single owner on the GUI thread. The caller supplies monotonic time and executes
// the returned request asynchronously. Every issued request must complete once.
class Session
{
public:
    [[nodiscard]] const Snapshot& snapshot() const
    {
        return snapshot_;
    }
    [[nodiscard]] Error open(MonotonicTime now);
    [[nodiscard]] Error play(MonotonicTime now);
    [[nodiscard]] Error pause(MonotonicTime now);
    enum class SeekMode : std::uint8_t { PreservePlayback, ReviewPaused };
    [[nodiscard]] Error seek(Milliseconds target, MonotonicTime now,
                             SeekMode mode = SeekMode::PreservePlayback);
    void stop();

    [[nodiscard]] std::optional<Request> poll(MonotonicTime now);
    void complete(Request request, const Result<Observation>& result, MonotonicTime now);

private:
    [[nodiscard]] Milliseconds cursorAt(MonotonicTime now) const;
    void beginSeek(Milliseconds target, bool resume, MonotonicTime now);
    void checkDeadline(MonotonicTime now);
    void fail(Failure error, MonotonicTime now);
    void transition(Phase phase);
    void clear();

    Snapshot snapshot_;
    std::optional<Request> inFlight_;
    std::uint64_t nextSession_{};
    std::uint64_t nextRequest_{};
    MonotonicTime anchor_{};
    Milliseconds anchorCursor_{};
    MonotonicTime waitingSince_{};
    bool resume_{};
};

} // namespace gcs
