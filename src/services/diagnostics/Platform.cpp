#include <gcs/diagnostics/Platform.h>

#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QJsonDocument>
#include <QtCore/QSaveFile>
#include <QtCore/QUuid>

#ifdef Q_OS_LINUX
#include <time.h>
#endif

namespace gcs::diag
{
#ifdef Q_OS_LINUX
namespace
{
QByteArray read(const QString& path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return {};
    return file.read(65536);
}

std::optional<Count> number(const QByteArray& value)
{
    bool ok{};
    const auto parsed = value.simplified().split(' ').first().toULongLong(&ok);
    if (ok)
        return parsed;
    return {};
}

std::optional<Count> field(const QList<QByteArray>& lines, const QByteArray& key)
{
    for (const auto& line : lines)
        if (line.startsWith(key))
            return number(line.sliced(key.size()));
    return {};
}

std::optional<Count> deviceBusy()
{
    // Device-wide DRM telemetry. Do not guess which device to report on a multi-GPU host.
    const QDir drm("/sys/class/drm");
    const auto devices = drm.entryList({"renderD[0-9]*"}, QDir::Dirs);
    if (devices.size() != 1)
        return {};
    const auto value = number(read(drm.filePath(devices.first() + "/device/gpu_busy_percent")));
    if (value && *value <= 100)
        return value;
    return {};
}
} // namespace
#endif

Resources probe()
{
    Resources result;
#ifdef Q_OS_LINUX
    timespec cpu{};
    if (clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &cpu) == 0)
        result.cpuNs =
            static_cast<Count>(cpu.tv_sec) * 1000000000U + static_cast<Count>(cpu.tv_nsec);
    result.at = video::Clock::now();
    result.writeBytes = field(read("/proc/self/io").split('\n'), "write_bytes:");
    const auto status = read("/proc/self/status").split('\n');
    result.residentKiB = field(status, "VmRSS:");
    result.threads = field(status, "Threads:");
    result.gpuPercent = deviceBusy();
#else
    result.at = video::Clock::now();
#endif
    return result;
}

Export writeReport(const QString& directory, const QJsonObject& report)
{
    if (directory.isEmpty() || !QDir::isAbsolutePath(directory) || !QDir().mkpath(directory))
        return {{}, QStringLiteral("Cannot create the reports directory")};
    const auto path = QDir(directory).filePath(
        "engineering-" + QUuid::createUuid().toString(QUuid::WithoutBraces) + ".json");
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        return {{}, file.errorString()};
    const auto bytes = QJsonDocument(report).toJson(QJsonDocument::Indented);
    if (file.write(bytes) != bytes.size() || !file.commit())
        return {{}, file.errorString()};
    return {path, {}};
}
} // namespace gcs::diag
