#pragma once

#include <gcs/domain/media/Video.h>

#include <array>
#include <atomic>
#include <mutex>

namespace gcs::diag
{
using Time = video::Clock::time_point;
using Duration = video::Clock::duration;
using Count = std::uint64_t;
[[nodiscard]] double milliseconds(Duration duration);
[[nodiscard]] std::optional<double> rate(std::optional<Count> before, std::optional<Count> after,
                                         Duration interval);

struct Percentiles {
    std::size_t count{};
    double p50{}, p95{}, p99{};
};

// Bounded nearest-rank distribution. No allocation on the producer path.
class Window final
{
public:
    static constexpr std::size_t capacity = 2048;
    static constexpr auto horizon = std::chrono::seconds(60);
    void add(Time start, Time end);
    [[nodiscard]] Percentiles summarize(Time now) const;

private:
    struct Entry {
        Time end;
        Duration duration;
    };
    std::array<Entry, capacity> entries_{};
    std::size_t next_{};
    std::size_t size_{};
};

struct RenderStats {
    Window intervals;
    Window responses;
    Count videoSwaps{};
    Count swaps{};
    Count coalesced{};
    Count missed{};
};

// Direct Qt callbacks hold shared ownership, never a pointer to a GUI object.
// A press is eligible only after the next synchronization begins.
class RenderSampler final
{
public:
    explicit RenderSampler(Count initialTextures) : textures_(initialTextures) {}
    void press(Time now);
    void synchronize();
    void swap(Time now, Count textures);
    [[nodiscard]] RenderStats snapshot() const;

private:
    mutable std::mutex mutex_;
    std::atomic<Count> missed_{};
    Count textures_;
    std::optional<Time> last_;
    std::optional<Time> pending_;
    std::optional<Time> eligible_;
    RenderStats values_;
};
} // namespace gcs::diag
