#pragma once

#include <gcs/contracts/Source.h>

#include <functional>
#include <vector>

namespace gcs
{
inline constexpr std::size_t maximumRows = 100'000;
static_assert(sizeof(FlightState) * maximumRows <= maximumRecordingBytes);

using RecordingRows = std::vector<FlightState>;

// A worker invokes this once to obtain a complete, validated timeline. The
// adapter owns format-specific diagnostics. No partial rows escape on failure.
using RecordingReader = std::function<Result<RecordingRows>(const std::stop_token&)>;
} // namespace gcs
