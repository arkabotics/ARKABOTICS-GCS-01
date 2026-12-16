#include <gcs/infrastructure/Preferences.h>

#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QStorageInfo>
#include <QtCore/QSysInfo>
#include <QtCore/QThread>
#ifdef Q_OS_WIN
#include <QtCore/qt_windows.h>
#endif

#include <algorithm>
#include <limits>

namespace gcs
{
namespace
{
constexpr std::uint64_t mib = 1024 * 1024;
#ifdef Q_OS_LINUX
QByteArray readProbe(const QString& path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return {};
    }
    return file.read(16384).trimmed();
}

void linuxMemory(HardwareCapabilities& h)
{
    const auto lines = readProbe(QStringLiteral("/proc/meminfo")).split('\n');
    for (const auto& line : lines) {
        const auto fields = line.simplified().split(' ');
        if (fields.size() != 3 || fields.last() != "kB") {
            continue;
        }
        bool ok = false;
        const auto amount = fields.at(1).toULongLong(&ok) / 1024;
        if (ok && fields.first() == "MemTotal:") {
            h.totalMiB = amount;
        } else if (ok && fields.first() == "MemAvailable:") {
            h.availableMiB = amount;
        }
    }
    // A container may expose host totals in /proc. Respect a visible cgroup v2 limit.
    bool limited = false;
    const auto limit = readProbe(QStringLiteral("/sys/fs/cgroup/memory.max")).toULongLong(&limited);
    if (limited && h.totalMiB) {
        h.totalMiB = std::min<std::uint64_t>(*h.totalMiB, limit / mib);
        bool ok = false;
        const auto used =
            readProbe(QStringLiteral("/sys/fs/cgroup/memory.current")).toULongLong(&ok);
        if (ok && h.availableMiB) {
            h.availableMiB =
                std::min<std::uint64_t>(*h.availableMiB, (limit - std::min(limit, used)) / mib);
        } else {
            h.availableMiB.reset();
        }
    }
    const auto cpu = readProbe(QStringLiteral("/sys/fs/cgroup/cpu.max")).split(' ');
    if (cpu.size() == 2) {
        const auto quota = cpu.first().toLongLong();
        const auto period = cpu.last().toLongLong();
        if (quota > 0 && period > 0 && quota / period <= std::numeric_limits<int>::max()) {
            h.cpuQuota = std::max(1, static_cast<int>(quota / period));
        }
    }
}

void linuxTemperature(HardwareCapabilities& h)
{
    for (int zone = 0; zone < 32; ++zone) {
        const auto path = QStringLiteral("/sys/class/thermal/thermal_zone%1/").arg(zone);
        bool ok = false;
        const int temp = readProbe(path + QStringLiteral("temp")).toInt(&ok);
        if (ok && temp >= -50000 && temp <= 200000) {
            h.temperatureC = temp / 1000.0;
            h.thermalZone = readProbe(path + QStringLiteral("type")).left(32).toStdString();
            break;
        }
    }
}
#endif
} // namespace

HardwareCapabilities probeHardware()
{
    HardwareCapabilities h;
    h.architecture = QSysInfo::currentCpuArchitecture().toStdString();
    const auto cores = QThread::idealThreadCount();
    if (cores > 0) {
        h.logicalCores = cores;
    }
    const QStorageInfo home(QDir::homePath());
    if (home.isValid() && home.isReady() && home.bytesAvailable() >= 0) {
        h.storageFreeMiB = static_cast<std::uint64_t>(home.bytesAvailable()) / mib;
    }
#ifdef Q_OS_LINUX
    linuxMemory(h);
    linuxTemperature(h);
#elif defined(Q_OS_WIN)
    MEMORYSTATUSEX status{};
    status.dwLength = sizeof(status);
    if (GlobalMemoryStatusEx(&status)) {
        h.totalMiB = status.ullTotalPhys / mib;
        h.availableMiB = status.ullAvailPhys / mib;
    }
#endif
    // Software is a public Qt Quick adaptation. Respect an explicit deployment override.
    const auto forced = qgetenv("QT_QUICK_BACKEND");
    h.softwareBackend =
        forced.isEmpty() || forced == "software" ? Support::Supported : Support::Unsupported;
    return h;
}
} // namespace gcs
