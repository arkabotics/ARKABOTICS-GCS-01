#pragma once

#include <gcs/contracts/Recording.h>

namespace gcs
{
class Recording final : public Source
{
public:
    explicit Recording(RecordingReader reader);
    [[nodiscard]] Result<Observation> readAt(Milliseconds cursor,
                                             const std::stop_token& stop = {}) override;

private:
    RecordingReader reader_;
    RecordingRows rows_;
};
} // namespace gcs
