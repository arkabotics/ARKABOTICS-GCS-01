#include <QtCore/QSysInfo>
#include <gcs/presentation/SettingsModel.h>

#include <utility>

namespace gcs
{
namespace
{
QString name(PerformanceProfile profile)
{
    switch (profile) {
    case PerformanceProfile::Auto:
        return SettingsModel::tr("Auto");
    case PerformanceProfile::Efficiency:
        return SettingsModel::tr("Efficiency");
    case PerformanceProfile::Balanced:
        return SettingsModel::tr("Balanced");
    case PerformanceProfile::HighPerformance:
        return SettingsModel::tr("High Performance");
    case PerformanceProfile::Custom:
        return SettingsModel::tr("Custom");
    }
    Q_UNREACHABLE();
}

QString rendererName(Renderer renderer)
{
    switch (renderer) {
    case Renderer::Software:
        return SettingsModel::tr("Software");
    case Renderer::OpenGL:
        return QStringLiteral("OpenGL");
    case Renderer::Vulkan:
        return QStringLiteral("Vulkan");
    case Renderer::Direct3D11:
        return QStringLiteral("Direct3D 11");
    case Renderer::Direct3D12:
        return QStringLiteral("Direct3D 12");
    case Renderer::Metal:
        return QStringLiteral("Metal");
    case Renderer::OpenVG:
        return QStringLiteral("OpenVG");
    case Renderer::Null:
        return SettingsModel::tr("No output");
    case Renderer::Unknown:
        return SettingsModel::tr("Unavailable");
    }
    Q_UNREACHABLE();
}

QString support(Support status)
{
    switch (status) {
    case Support::Unknown:
        return SettingsModel::tr("Unverified");
    case Support::Supported:
        return SettingsModel::tr("Verified");
    case Support::Unsupported:
        return SettingsModel::tr("Unsupported on this path");
    }
    Q_UNREACHABLE();
}
} // namespace

QStringList SettingsModel::systemInfo() const
{
    return {QStringLiteral(GCS_VERSION), QString::fromLatin1(qVersion()),
            QSysInfo::kernelType() + " " + QSysInfo::kernelVersion(),
            QSysInfo::currentCpuArchitecture(), QSysInfo::buildAbi()};
}

QString SettingsModel::activeName() const
{
    return view_.requested == PerformanceProfile::Auto ? tr("Auto · %1").arg(name(view_.active))
                                                       : name(view_.active);
}

QString SettingsModel::recommendedName() const
{
    return name(view_.recommended);
}

QString SettingsModel::explanation() const
{
    switch (view_.reason) {
    case Basis::Incomplete:
        return tr("Startup data is incomplete. Use conservative limits.");
    case Basis::LowMemory:
        return tr("Limited memory at startup favors releasing unused resources.");
    case Basis::LimitedCpu:
        return tr("Four or fewer available cores favor lighter rendering.");
    case Basis::Software:
        return tr("Software rendering uses CPU time for the interface.");
    case Basis::Standard:
        return tr("This host has room for standard effects and moderate caching.");
    case Basis::Headroom:
        return tr("Verified graphics and available memory allow more retention.");
    }
    Q_UNREACHABLE();
}

QList<int> SettingsModel::choices() const
{
    const auto& c = view_.choices;
    return {c.animations,
            c.translucent,
            c.detailed,
            static_cast<int>(c.backend),
            c.powerSaving,
            static_cast<int>(c.retention),
            c.keepPreview,
            c.keepSetup,
            static_cast<int>(c.sampling)};
}

void SettingsModel::publish(SettingsView next)
{
    const bool changed = next.effective != view_.effective;
    view_ = std::move(next);
    emit stateChanged();
    if (changed) {
        emit effectiveChanged();
    }
}

void SettingsModel::publishHardware(const HardwareCapabilities& h)
{
    const auto unknown = tr("Unavailable");
    QString processor = h.architecture.empty() ? unknown : QString::fromStdString(h.architecture);
    if (h.logicalCores) {
        processor += tr(" · %1 logical").arg(*h.logicalCores);
    }
    if (h.cpuQuota && (!h.logicalCores || *h.cpuQuota < *h.logicalCores)) {
        processor += tr(" · %1 quota").arg(*h.cpuQuota);
    }
    const auto gib = [&](const auto& value) {
        return value ? tr("%1 GiB").arg(static_cast<double>(*value) / 1024, 0, 'f', 1) : unknown;
    };
    QString display =
        h.displayWidth > 0 ? tr("%1 × %2").arg(h.displayWidth).arg(h.displayHeight) : unknown;
    if (h.refreshHz) {
        display += tr(" · %1 Hz").arg(*h.refreshHz, 0, 'f', 0);
    }
    QStringList rows{processor,
                     gib(h.availableMiB) + " / " + gib(h.totalMiB),
                     display,
                     rendererName(h.renderer),
                     support(h.acceleration),
                     gib(h.storageFreeMiB),
                     h.temperatureC ? tr("%1 °C  %2")
                                          .arg(*h.temperatureC, 0, 'f', 1)
                                          .arg(QString::fromStdString(h.thermalZone))
                                    : unknown,
                     h.mediaAcceleration == Support::Unknown ? tr("Unverified")
                                                             : support(h.mediaAcceleration)};
    if (rows != hardware_) {
        hardware_ = std::move(rows);
        emit hardwareChanged();
    }
}
} // namespace gcs
