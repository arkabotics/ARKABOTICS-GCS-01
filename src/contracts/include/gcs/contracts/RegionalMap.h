#pragma once

#include <chrono>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace gcs::maps
{
enum class Availability : std::uint8_t {
    Online,
    Cached,
    OfflineCoverageAvailable,
    Partial,
    Unavailable
};
enum class Archive : std::uint8_t { MBTiles, PMTiles };
struct Coverage {
    Archive format;
    std::chrono::sys_days downloaded;
    std::string attribution;
};

// Future read-only, operator-authorized archives. A coverage claim requires all
// dependencies (style, fonts, sprites and tiles) for the requested viewport.
struct Region {
    double westDeg, southDeg, eastDeg, northDeg;
    unsigned zoom;
};
class RegionalMap
{
public:
    virtual ~RegionalMap() = default;
    [[nodiscard]] virtual std::optional<Coverage> verifiedCoverage(const Region&) const = 0;
    // XYZ addressing. Implementations must reject oversize resources before allocation.
    [[nodiscard]] virtual std::optional<std::vector<std::uint8_t>>
    tile(unsigned z, unsigned x, unsigned y, std::size_t maxBytes) const = 0;
};
} // namespace gcs::maps
