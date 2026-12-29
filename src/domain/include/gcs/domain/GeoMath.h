#pragma once

#include <cmath>

namespace gcs::geo
{
inline constexpr double mercatorLatitude = 85.0511287798066;
inline constexpr double earthCircumferenceM = 40075016.686;

[[nodiscard]] inline bool mercatorContains(double latitude)
{
    return std::isfinite(latitude) && std::abs(latitude) <= mercatorLatitude;
}

// Pick the world copy nearest the reference longitude. The reference may be
// outside the canonical interval while projecting a continuous track.
[[nodiscard]] inline double nearestLongitude(double longitude, double reference)
{
    return reference + std::remainder(longitude - reference, 360.);
}
} // namespace gcs::geo
