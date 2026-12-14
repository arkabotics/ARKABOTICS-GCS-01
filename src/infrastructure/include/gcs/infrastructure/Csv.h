#pragma once

#include <gcs/contracts/Recording.h>
#include <string_view>

namespace gcs
{
// Parse CSV v1 synchronously on the source worker. The caller owns the bytes.
[[nodiscard]] Result<RecordingRows> parseRecordingCsv(std::string_view bytes,
                                                      const std::stop_token& stop);
} // namespace gcs
