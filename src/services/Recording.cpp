#include <gcs/services/Recording.h>

#include <algorithm>
#include <iterator>
#include <utility>

namespace gcs
{
Recording::Recording(RecordingReader reader) : reader_(std::move(reader)) {}

Result<Observation> Recording::readAt(Milliseconds cursor, const std::stop_token& stop)
{
    if (stop.stop_requested()) {
        return Failure{Error::Cancelled};
    }
    if (!rows_) {
        if (!reader_) {
            return Failure{Error::SourceFailure};
        }
        auto result = reader_(stop);
        if (const auto* failure = std::get_if<Failure>(&result)) {
            return *failure;
        }
        auto& candidate = std::get<RecordingRows>(result);
        // A replacement reader must also satisfy the binary search preconditions.
        if (candidate.empty() || candidate.size() > maximumRows ||
            candidate.front().time != Milliseconds::zero() ||
            candidate.back().time > maximumDuration) {
            return Failure{Error::InvalidResponse};
        }
        for (std::size_t i = 0; i < candidate.size(); ++i) {
            if (stop.stop_requested()) {
                return Failure{Error::Cancelled};
            }
            if (candidate[i].sequence != i || hasInvalidField(candidate[i]) ||
                (i > 0 && candidate[i].time <= candidate[i - 1].time)) {
                return Failure{Error::InvalidResponse};
            }
        }
        rows_ = std::make_shared<const RecordingRows>(std::move(candidate));
        reader_ = {};
    }
    const auto duration = rows_->back().time;
    if (cursor < Milliseconds::zero() || cursor > duration) {
        return Failure{Error::OutOfRange};
    }
    const auto next = std::ranges::upper_bound(*rows_, cursor, {}, &FlightState::time);
    return Observation{
        {SourceKind::Recording, duration, 1, std::nullopt}, *std::prev(next), std::nullopt};
}

Timeline Recording::timeline() const
{
    if (!rows_)
        return {};
    return {rows_->size(), [rows = rows_](std::size_t index) { return rows->at(index); }};
}

} // namespace gcs
