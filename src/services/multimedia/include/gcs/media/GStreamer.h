#pragma once

#include <gcs/media/Backend.h>

namespace gcs::video
{
[[nodiscard]] std::shared_ptr<const Backend> makeGStreamer();
} // namespace gcs::video
