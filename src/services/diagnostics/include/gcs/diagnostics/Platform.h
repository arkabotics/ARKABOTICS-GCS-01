#pragma once

#include <QtCore/QJsonObject>
#include <QtCore/QString>
#include <gcs/diagnostics/Measurements.h>

namespace gcs::diag
{
struct Resources {
    Time at{};
    std::optional<Count> cpuNs;
    std::optional<Count> writeBytes;
    std::optional<Count> residentKiB;
    std::optional<Count> threads;
    std::optional<Count> gpuPercent;
    std::optional<Count> freeBytes;
};

// Worker only. Missing counters remain unavailable, including on unsupported hosts.
[[nodiscard]] Resources probe();
struct Export {
    QString path;
    QString error;
};
[[nodiscard]] Export writeReport(const QString& directory, const QJsonObject& report);
} // namespace gcs::diag
