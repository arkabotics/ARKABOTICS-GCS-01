#pragma once

#include <gcs/domain/Performance.h>

namespace gcs
{

struct Recommendation {
    PerformanceProfile profile = PerformanceProfile::Efficiency;
    Basis reason = Basis::Incomplete;
};
struct PerformancePlan {
    PerformanceProfile selected{};
    RenderingConfiguration requested;
    RenderingConfiguration effective;
    bool restartRequired{};
    bool backendUnavailable{};
};

// Pure decisions. The owner freezes the recommendation after the first renderer observation.
[[nodiscard]] Recommendation recommend(const HardwareCapabilities& hardware);
[[nodiscard]] RenderingConfiguration configuration(const PerformanceSettings& value,
                                                   Recommendation recommendation);
[[nodiscard]] PerformancePlan resolve(const PerformanceSettings& value,
                                      Recommendation recommendation, Support softwareSupport,
                                      Backend launched);
} // namespace gcs
