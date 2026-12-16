#pragma once

#include <gcs/contracts/Preferences.h>

#include <QtCore/QString>

namespace gcs
{
class JsonSettings final : public SettingsRepository
{
public:
    explicit JsonSettings(QString fileName);
    [[nodiscard]] StoredSettings load() const override;
    [[nodiscard]] StoredSettings save(const PerformanceSettings& value,
                                      const std::string& expectedRevision,
                                      bool repair) const override;

private:
    QString path_;
};

[[nodiscard]] HardwareCapabilities probeHardware();
} // namespace gcs
