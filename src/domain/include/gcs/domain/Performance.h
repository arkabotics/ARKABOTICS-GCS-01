#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace gcs
{
enum class PerformanceProfile : std::uint8_t {
    Auto,
    Efficiency,
    Balanced,
    HighPerformance,
    Custom
};
enum class Retention : std::uint8_t { Release, Graphics, Scene };
enum class Sampling : std::uint8_t { Manual, FiveSeconds, OneSecond };
enum class Backend : std::uint8_t { Platform, Software };
enum class Basis : std::uint8_t { Incomplete, LowMemory, LimitedCpu, Software, Standard, Headroom };
enum class Support : std::uint8_t { Unknown, Unsupported, Supported };
enum class Renderer : std::uint8_t {
    Unknown,
    Software,
    OpenGL,
    Vulkan,
    Direct3D11,
    Direct3D12,
    Metal,
    OpenVG,
    Null
};

// A bounded shell policy. No source, codec, recording or transport controls.
struct RenderingConfiguration {
    bool animations = true;
    bool translucent = true;
    bool detailed = true;
    bool keepPreview = true;
    bool keepSetup = false;
    bool powerSaving = false;
    Retention retention = Retention::Graphics;
    Sampling sampling = Sampling::FiveSeconds;
    Backend backend = Backend::Platform;
    bool operator==(const RenderingConfiguration&) const = default;
};

struct PerformanceSettings {
    static constexpr int schema = 2;
    PerformanceProfile profile = PerformanceProfile::Auto;
    RenderingConfiguration custom;
    bool operator==(const PerformanceSettings&) const = default;
};

struct HardwareCapabilities {
    std::string architecture;
    std::optional<int> logicalCores;
    std::optional<int> cpuQuota;
    std::optional<std::uint64_t> totalMiB;
    std::optional<std::uint64_t> availableMiB;
    std::optional<std::uint64_t> storageFreeMiB;
    std::optional<double> temperatureC;
    std::string thermalZone;
    int displayWidth{};
    int displayHeight{};
    std::optional<double> refreshHz;
    Renderer renderer = Renderer::Unknown;
    Support acceleration = Support::Unknown;
    Support softwareBackend = Support::Unknown;
    Support mediaAcceleration = Support::Unknown;
};

[[nodiscard]] std::optional<PerformanceProfile> profileFromKey(std::string_view key);
[[nodiscard]] std::string_view profileKey(PerformanceProfile profile);
[[nodiscard]] bool valid(const PerformanceSettings& settings);
} // namespace gcs
