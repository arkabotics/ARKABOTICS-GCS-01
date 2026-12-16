#include <gcs/domain/Performance.h>

#include <array>

namespace gcs
{
namespace
{
constexpr std::array<std::string_view, 5> keys{"auto", "efficiency", "balanced", "high-performance",
                                               "custom"};
}

std::optional<PerformanceProfile> profileFromKey(std::string_view key)
{
    if (key == "embedded-efficiency") {
        return PerformanceProfile::Efficiency;
    }
    for (std::size_t i = 0; i < keys.size(); ++i) {
        if (keys[i] == key) {
            return static_cast<PerformanceProfile>(i);
        }
    }
    return std::nullopt;
}

std::string_view profileKey(PerformanceProfile profile)
{
    const auto index = static_cast<std::size_t>(profile);
    return index < keys.size() ? keys[index] : std::string_view{};
}

bool valid(const PerformanceSettings& settings)
{
    const auto& c = settings.custom;
    return !profileKey(settings.profile).empty() && c.sampling <= Sampling::OneSecond &&
           c.retention <= Retention::Scene && c.backend <= Backend::Software;
}
} // namespace gcs
