#pragma once
#include <gcs/domain/media/Capture.h>

namespace gcs::video
{
inline constexpr std::uint64_t MiB = 1024 * 1024;
inline constexpr std::uint64_t videoQuota = 16384 * MiB;
inline constexpr std::uint64_t freeFloor = 512 * MiB;
inline constexpr std::uint64_t writeWindow = 4 * MiB;
inline constexpr std::uint64_t closeReserve = 64 * MiB;
inline constexpr std::uint64_t queueBytes = 32 * MiB;
inline constexpr std::size_t maxFrames = 18000;

enum class Space : std::uint8_t { Ready, Warning, Denied };
[[nodiscard]] Space admit(std::uint64_t available, std::uint64_t used, std::uint64_t remainingFile);
[[nodiscard]] bool encodable(const Format& format);
[[nodiscard]] std::chrono::nanoseconds framePeriod(const Format& format);
} // namespace gcs::video
