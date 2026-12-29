#pragma once

#include <cstddef>

namespace gcs::maps
{
struct PerformanceBudget {
    int markerMs;
    int trailMs;
    int frameMs;
    std::size_t trailStride;
    double maximumPixelRatio;
    unsigned cacheMiB;
};

constexpr PerformanceBudget budget(int profile)
{
    switch (profile) {
    case 0:
        return {125, 500, 50, 4, 0.85, 16};
    case 2:
        return {33, 120, 16, 1, 2., 32};
    default:
        return {66, 250, 33, 2, 1., 32};
    }
}
} // namespace gcs::maps
