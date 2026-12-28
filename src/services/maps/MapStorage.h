#pragma once

#include <QtCore/QFutureWatcher>
#include <QtCore/QTimer>

namespace gcs
{
inline constexpr unsigned mapCacheLimit = 32U * 1024U * 1024U;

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
    void prepare();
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
        return cachePath_;
    }
    bool writable() const
    {
        return writable_;
    }
signals:
    void prepared();
    void storageChanged();

private:
    struct Loaded {
        Viewport camera;
        QString cache;
        bool writable{true};
    };
    void save();
    QFutureWatcher<Loaded> read_;
    QFutureWatcher<bool> write_;
    QTimer debounce_;
    QString path_, cachePath_;
    Viewport camera_;
    bool initialized_{}, started_{}, ready_{}, dirty_{}, writable_{true};
};
} // namespace gcs
