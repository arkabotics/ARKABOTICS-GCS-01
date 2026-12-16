#pragma once

#include <gcs/domain/Performance.h>

#include <functional>
#include <string>

namespace gcs
{
// Worker-only ports. The revision is an opaque content token, never a path.
enum class StoreStatus : std::uint8_t {
    Ready,
    Missing,
    Migrated,
    Invalid,
    Newer,
    TooLarge,
    Unavailable,
    Conflict
};
struct StoredSettings {
    PerformanceSettings value;
    StoreStatus status = StoreStatus::Missing;
    std::string revision;
};

class SettingsRepository
{
public:
    virtual ~SettingsRepository() = default;
    [[nodiscard]] virtual StoredSettings load() const = 0;
    [[nodiscard]] virtual StoredSettings save(const PerformanceSettings& value,
                                              const std::string& expectedRevision,
                                              bool repair) const = 0;
};

// Invoked serially. Screen and scene graph information is supplied separately on the GUI thread.
using HardwareProbe = std::function<HardwareCapabilities()>;
} // namespace gcs
