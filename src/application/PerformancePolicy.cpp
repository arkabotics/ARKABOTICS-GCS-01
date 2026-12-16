#include <gcs/application/PerformancePolicy.h>

#include <algorithm>

namespace gcs
{
Recommendation recommend(const HardwareCapabilities& h)
{
    using P = PerformanceProfile;
    if (!h.logicalCores || *h.logicalCores <= 0 || !h.totalMiB || !h.availableMiB ||
        *h.availableMiB > *h.totalMiB) {
        return {};
    }
    if (*h.totalMiB <= 4096 || *h.availableMiB < 1536) {
        return {P::Efficiency, Basis::LowMemory};
    }
    const auto cores = std::min(*h.logicalCores, h.cpuQuota.value_or(*h.logicalCores));
    if (cores <= 4) {
        return {P::Efficiency, Basis::LimitedCpu};
    }
    if (h.renderer == Renderer::Software || h.renderer == Renderer::Null ||
        h.acceleration == Support::Unsupported) {
        return {P::Efficiency, Basis::Software};
    }
    if (h.renderer == Renderer::Unknown) {
        return {};
    }
    if (cores >= 8 && *h.totalMiB >= 16384 && *h.availableMiB >= 8192 &&
        h.acceleration == Support::Supported) {
        return {P::HighPerformance, Basis::Headroom};
    }
    return {P::Balanced, Basis::Standard};
}

RenderingConfiguration configuration(const PerformanceSettings& value,
                                     Recommendation recommendation)
{
    using P = PerformanceProfile;
    const auto profile = value.profile == P::Auto ? recommendation.profile : value.profile;
    if (profile == P::Custom) {
        return value.custom;
    }
    RenderingConfiguration config;
    if (profile == P::Efficiency) {
        config.animations = false;
        config.translucent = false;
        config.detailed = false;
        config.keepPreview = false;
        config.powerSaving = true;
        config.retention = Retention::Release;
        config.sampling = Sampling::Manual;
    } else if (profile == P::HighPerformance) {
        config.keepSetup = true;
        config.retention = Retention::Scene;
        // Faster sampling is opt-in even on larger machines.
    }
    return config;
}

PerformancePlan resolve(const PerformanceSettings& value, Recommendation recommendation,
                        Support softwareSupport, Backend launched)
{
    PerformancePlan plan;
    plan.selected =
        value.profile == PerformanceProfile::Auto ? recommendation.profile : value.profile;
    plan.requested = configuration(value, recommendation);
    plan.effective = plan.requested;
    auto& active = plan.effective;
    if (active.powerSaving) {
        active.retention = Retention::Release;
        active.keepPreview = false;
        active.keepSetup = false;
        active.sampling = Sampling::Manual;
    }
    plan.backendUnavailable =
        active.backend == Backend::Software && softwareSupport != Support::Supported;
    const auto nextLaunch = plan.backendUnavailable ? Backend::Platform : active.backend;
    plan.restartRequired = nextLaunch != launched;
    active.backend = launched;
    return plan;
}
} // namespace gcs
