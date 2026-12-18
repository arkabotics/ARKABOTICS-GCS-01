#pragma once

#include <gcs/contracts/Source.h>

namespace gcs
{

class Simulation final : public Source
{
public:
    explicit Simulation(Scenario scenario = Scenario::Normal, std::uint32_t seed = 1);
    [[nodiscard]] Result<Observation> readAt(Milliseconds cursor,
                                             const std::stop_token& stop = {}) override;

    [[nodiscard]] Timeline timeline() const override;

private:
    Scenario scenario_;
    std::uint32_t seed_;
};

} // namespace gcs
