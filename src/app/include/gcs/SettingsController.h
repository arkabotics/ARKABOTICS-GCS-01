#pragma once

#include <gcs/application/PerformancePolicy.h>
#include <gcs/contracts/Preferences.h>
#include <gcs/presentation/SettingsModel.h>

#include <QtCore/QFutureWatcher>
#include <QtCore/QTimer>
#include <memory>

class QQuickWindow;

namespace gcs
{
// GUI-thread coordinator. Jobs capture only owned copies of their inputs and ports.
class SettingsController final : public QObject
{
    Q_OBJECT
public:
    SettingsController(std::shared_ptr<const SettingsRepository> store, HardwareProbe probe);
    void start(std::optional<PerformanceProfile> overrideProfile = {});
    void observeWindow(QQuickWindow& window);
    void shutdown();
    [[nodiscard]] SettingsModel& model()
    {
        return model_;
    }
    [[nodiscard]] const RenderingConfiguration& effective() const
    {
        return effective_;
    }
    [[nodiscard]] bool saving() const
    {
        return saving_;
    }

signals:
    void ready();
    void settled();
    void configurationChanged();

private:
    struct Startup {
        StoredSettings stored;
        HardwareCapabilities hardware;
    };
    void publish();
    void edit(int option, int value);
    void save();
    void finishSave();
    void refresh();
    void schedule();
    void observeRenderer(Renderer renderer);
    [[nodiscard]] bool locked() const;
    [[nodiscard]] bool dirty() const;
    [[nodiscard]] QString statusMessage() const;

    std::shared_ptr<const SettingsRepository> store_;
    HardwareProbe probe_;
    SettingsModel model_;
    StoredSettings stored_;
    PerformanceSettings applied_;
    PerformanceSettings draft_;
    RenderingConfiguration effective_;
    HardwareCapabilities hardware_;
    Recommendation recommendation_;
    Backend launched_ = Backend::Platform;
    QFutureWatcher<Startup> startup_;
    QFutureWatcher<StoredSettings> write_;
    QFutureWatcher<HardwareCapabilities> measurement_;
    QTimer timer_;
    QString error_;
    bool started_{};
    bool initialized_{};
    bool observed_{};
    bool override_{};
    bool resetting_{};
    bool saving_{};
    bool monitoring_{};
    bool measuring_{};
    bool closing_{};
};
} // namespace gcs
