#pragma once

#include "CacheGuard.h"
#include <QtCore/QFutureWatcher>
#include <QtCore/QTimer>
#include <array>

namespace gcs
{

// Longitude/latitude in WGS84 degrees, clockwise camera bearing in degrees.
struct Viewport {
    double lon{77.012}, lat{12.012}, zoom{13}, bearing{};
    bool operator==(const Viewport&) const = default;
};

// One application-owned viewport, independent of recorder and performance preferences.
class MapStorage final : public QObject
{
    Q_OBJECT
public:
    explicit MapStorage(QObject* parent);
    ~MapStorage() override;
    void prepare(bool economy);
    void remember(Viewport camera);
    bool ready() const
    {
        return ready_;
    }
    const Viewport& camera() const
    {
        return camera_;
    }
    QString cachePath() const
    {
        return cache().path;
    }
    const CacheAdmission& cache() const
    {
        return caches_[loadingEconomy_];
    }
    void monitor(bool active);
    bool offlineRequested() const
    {
        return offline_;
    }
    void requestOffline(bool enabled)
    {
        offline_ = enabled;
    }
    bool writable() const
    {
        return writable_;
    }
signals:
    void unsafeCache();
    void prepared();
    void storageChanged();

private:
    struct Loaded {
        Viewport camera;
        CacheAdmission cache;
        bool writable{true};
    };
    void save();
    QFutureWatcher<Loaded> read_;
    QFutureWatcher<bool> write_;
    QTimer debounce_;
    QTimer monitor_;
    QFutureWatcher<bool> budget_;
    std::array<CacheAdmission, 2> caches_;
    std::uint64_t monitorGeneration_{}, checkGeneration_{};
    bool economy_{}, loadingEconomy_{};
    QString path_;
    Viewport camera_;
    bool offline_ = qEnvironmentVariableIntValue("GCS_MAP_OFFLINE") == 1;
    bool initialized_{}, started_{}, ready_{}, dirty_{}, writable_{true};
};
} // namespace gcs
