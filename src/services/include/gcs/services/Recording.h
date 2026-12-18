#pragma once

#include <gcs/contracts/Recording.h>
#include <memory>

namespace gcs
{
class Recording final : public Source
{
public:
    explicit Recording(RecordingReader reader);
    [[nodiscard]] Result<Observation> readAt(Milliseconds cursor,
                                             const std::stop_token& stop = {}) override;

    [[nodiscard]] Timeline timeline() const override;

private:
    RecordingReader reader_;
    std::shared_ptr<const RecordingRows> rows_;
};
} // namespace gcs
