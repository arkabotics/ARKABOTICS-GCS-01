#include <algorithm>
#include <gcs/application/media/CapturePolicy.h>

namespace gcs::video
{
Space admit(std::uint64_t available, std::uint64_t used, std::uint64_t remainingFile)
{
    if (available <= freeFloor || used >= videoQuota)
        return Space::Denied;
    const auto room = std::min({available - freeFloor, videoQuota - used, remainingFile});
    if (room <= closeReserve + writeWindow)
        return Space::Denied;
    return room <= closeReserve + 2 * writeWindow ? Space::Warning : Space::Ready;
}

bool encodable(const Format& f)
{
    return f.layout == "BGRx" && f.width >= 16 && f.width <= 1920 && f.width % 2 == 0 &&
           f.height >= 16 && f.height <= 1080 && f.height % 2 == 0 && f.aspectWidth > 0 &&
           f.aspectHeight > 0 && f.rateDenominator > 0 &&
           f.rateNumerator >= 5LL * f.rateDenominator &&
           f.rateNumerator <= 60LL * f.rateDenominator;
}

std::chrono::nanoseconds framePeriod(const Format& format)
{
    if (!encodable(format))
        return {};
    return std::chrono::nanoseconds(
        (1000000000LL * format.rateDenominator + format.rateNumerator / 2) / format.rateNumerator);
}
} // namespace gcs::video
