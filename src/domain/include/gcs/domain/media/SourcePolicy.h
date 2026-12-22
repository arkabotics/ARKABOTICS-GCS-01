#pragma once
#include <gcs/domain/media/Video.h>

namespace gcs::video
{
// Describes acquisition semantics, independently of the installed plugin set.
// Network acquisition is live, without seek or a successful natural end.
enum class Origin : std::uint8_t { Pattern, LocalFile, Camera, Network };
enum class CapturePath : std::uint8_t { Unavailable, RawWithConsent, Encoded };
struct SourcePolicy {
    Origin origin;
    bool seekable{};
    bool naturalEnd{};
    CapturePath capture{};
};
[[nodiscard]] inline SourcePolicy policy(const Source& source)
{
    if (std::holds_alternative<Network>(source))
        return {Origin::Network, false, false, CapturePath::RawWithConsent};
    if (std::holds_alternative<Clip>(source))
        return {Origin::LocalFile, true, true, CapturePath::RawWithConsent};
    return {std::holds_alternative<Camera>(source) ? Origin::Camera : Origin::Pattern, false, false,
            CapturePath::RawWithConsent};
}

inline constexpr std::chrono::milliseconds frameExpiry{500};
[[nodiscard]] inline bool currentFrame(const Snapshot& state, Clock::time_point now)
{
    return state.phase == Phase::Running && state.latest && now >= state.latest->arrival &&
           now - state.latest->arrival < frameExpiry;
}
} // namespace gcs::video
