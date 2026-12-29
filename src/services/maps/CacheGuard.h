#pragma once

#include <QtCore/QLockFile>
#include <QtCore/QString>
#include <memory>

namespace gcs
{
inline constexpr unsigned mapCacheLimit = 32U * 1024U * 1024U;
inline constexpr qint64 mapVolumeLimit = 48LL * 1024 * 1024;

struct CacheAdmission {
    QString path;
    std::shared_ptr<QLockFile> lock;
    bool recovered{};
    QString modified;
};

// Worker-only. Only the first exclusive admission may move a damaged cache.
CacheAdmission admitCache(std::shared_ptr<QLockFile> lock);
bool cacheWithinBudget(const QString& path);
} // namespace gcs
