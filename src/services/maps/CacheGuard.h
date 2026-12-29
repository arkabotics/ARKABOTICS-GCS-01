#pragma once

#include <QtCore/QLockFile>
#include <QtCore/QString>
#include <gcs/application/media/CapturePolicy.h>
#include <memory>

namespace gcs
{
inline constexpr unsigned mapCacheLimit = 32U * 1024U * 1024U;
inline constexpr qint64 mapVolumeLimit = 48LL * 1024 * 1024;

// Match recorder admission before granting map write headroom.
[[nodiscard]] constexpr bool cacheHasSpace(qint64 available, bool economy)
{
    constexpr qint64 reserve = video::freeFloor + video::closeReserve + video::writeWindow;
    return available >= reserve + (economy ? mapVolumeLimit / 2 : mapVolumeLimit);
}

struct CacheAdmission {
    QString path;
    std::shared_ptr<QLockFile> lock;
    bool recovered{};
    QString modified;
};

// Worker-only. Only the first exclusive admission may move a damaged cache.
CacheAdmission admitCache(std::shared_ptr<QLockFile> lock, bool economy);
bool cacheWithinBudget(const QString& path, bool economy);
} // namespace gcs
