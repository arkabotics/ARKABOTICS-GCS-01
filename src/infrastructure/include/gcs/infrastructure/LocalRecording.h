#pragma once

#include <QtCore/QString>
#include <gcs/contracts/Recording.h>

namespace gcs
{
// This function performs synchronous I/O. Invoke only from a source worker.
[[nodiscard]] Result<RecordingRows> readLocalRecording(const QString& path,
                                                       const std::stop_token& stop);
} // namespace gcs
