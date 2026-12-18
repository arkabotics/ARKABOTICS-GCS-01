#include <gcs/diagnostics/Measurements.h>

#include <algorithm>
#include <utility>

namespace gcs::diag
{
double milliseconds(Duration duration)
{
    return std::chrono::duration<double, std::milli>(duration).count();
}

std::optional<double> rate(std::optional<Count> before, std::optional<Count> after,
                           Duration interval)
{
    if (!before || !after || *after < *before || interval <= Duration::zero())
        return {};
    return static_cast<double>(*after - *before) / std::chrono::duration<double>(interval).count();
}

void Window::add(Time start, Time end)
{
    if (end < start)
        return;
    entries_[next_] = {end, end - start};
    next_ = (next_ + 1) % capacity;
    size_ = std::min(size_ + 1, capacity);
}

Percentiles Window::summarize(Time now) const
{
    std::array<double, capacity> sorted;
    std::size_t n{};
    for (std::size_t i = 0; i < size_; ++i) {
        const auto& sample = entries_[i];
        if (sample.end <= now && now - sample.end < horizon)
            sorted[n++] = milliseconds(sample.duration);
    }
    if (n == 0)
        return {};
    std::sort(sorted.begin(), sorted.begin() + static_cast<std::ptrdiff_t>(n));
    const auto rank = [&](std::size_t p) { return sorted[(n * p + 99) / 100 - 1]; };
    return {n, rank(50), rank(95), rank(99)};
}

void RenderSampler::press(Time now)
{
    std::lock_guard lock(mutex_);
    if (pending_)
        ++values_.coalesced;
    else
        pending_ = now;
}

void RenderSampler::synchronize()
{
    std::unique_lock lock(mutex_, std::try_to_lock);
    if (!lock) {
        ++missed_;
        return;
    }
    if (pending_) {
        if (eligible_)
            ++values_.coalesced;
        else
            eligible_ = pending_;
        pending_.reset();
    }
}

void RenderSampler::swap(Time now, Count textures)
{
    std::unique_lock lock(mutex_, std::try_to_lock);
    if (!lock) {
        ++missed_;
        return;
    }
    if (last_)
        values_.intervals.add(*last_, now);
    last_ = now;
    if (eligible_) {
        values_.responses.add(*eligible_, now);
        eligible_.reset();
    }
    ++values_.swaps;
    if (textures > textures_)
        ++values_.videoSwaps;
    textures_ = textures;
}

RenderStats RenderSampler::snapshot() const
{
    std::lock_guard lock(mutex_);
    auto result = values_;
    result.missed = missed_.load();
    return result;
}
} // namespace gcs::diag
