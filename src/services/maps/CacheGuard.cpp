#include "CacheGuard.h"
#include <QtCore/QDateTime>
#include <QtCore/QDir>
#include <QtCore/QStandardPaths>
#include <QtCore/QStorageInfo>
#include <QtCore/QTimeZone>
#include <QtCore/QUuid>
#include <QtSql/QSqlDatabase>
#include <QtSql/QSqlError>
#include <QtSql/QSqlQuery>
#ifdef Q_OS_UNIX
#include <sys/stat.h>
#endif

namespace gcs
{
namespace
{
bool safeFile(const QString& name)
{
    const QFileInfo info(name);
    if (info.isSymLink())
        return false;
    if (!info.exists())
        return true;
#ifdef Q_OS_UNIX
    struct stat entry{};
    if (::lstat(QFile::encodeName(name).constData(), &entry) || entry.st_nlink != 1)
        return false;
#endif
    return info.isFile() && info.isWritable();
}

bool space(const QString& path, bool economy)
{
    const QFileInfo directory(QFileInfo(path).absolutePath());
    const QStorageInfo volume(directory.absoluteFilePath());
    return !directory.isSymLink() && directory.isWritable() && volume.isReady() &&
           !volume.isReadOnly() && cacheHasSpace(volume.bytesAvailable(), economy);
}

enum class Check : std::uint8_t { Ready, Damaged, Unavailable };

Check inspect(const QSqlDatabase& db, QString& modified)
{
    QSqlQuery query(db);
    auto failure = [&] {
        const auto code = query.lastError().nativeErrorCode().toInt();
        // SQLITE_CORRUPT and SQLITE_NOTADB only. Never repair a busy or inaccessible DB.
        return code == 11 || code == 26 ? Check::Damaged : Check::Unavailable;
    };
    if (!query.exec("PRAGMA quick_check(1)") || !query.next())
        return failure();
    if (query.value(0).toString() != "ok")
        return Check::Damaged;
    // This diagnostic is specific to the pinned engine. Never change its schema.
    if (!query.exec("SELECT count(*) FROM sqlite_master WHERE type='table' AND name IN "
                    "('resources','tiles')") ||
        !query.next() || query.value(0).toInt() != 2)
        return Check::Unavailable;
    if (query.exec("SELECT max(modified) FROM tiles WHERE data IS NOT NULL") && query.next() &&
        !query.isNull(0))
        modified = QDateTime::fromSecsSinceEpoch(query.value(0).toLongLong(), QTimeZone::UTC)
                       .date()
                       .toString(Qt::ISODate);
    return Check::Ready;
}

Check checkDatabase(const QString& path, QString& modified)
{
    if (!QFileInfo::exists(path))
        return Check::Ready;
    if (QFileInfo(path).size() == 0)
        return Check::Damaged;
    const auto connection = QUuid::createUuid().toString();
    Check result = Check::Unavailable;
    {
        auto db = QSqlDatabase::addDatabase("QSQLITE", connection);
        db.setConnectOptions("QSQLITE_OPEN_READONLY;QSQLITE_BUSY_TIMEOUT=150");
        db.setDatabaseName(path);
        if (db.open())
            result = inspect(db, modified);
    }
    QSqlDatabase::removeDatabase(connection);
    return result;
}

const QStringList sidecars{"-wal", "-shm", "-journal"};
} // namespace

bool cacheWithinBudget(const QString& path, bool economy)
{
    const auto limit = economy ? mapVolumeLimit / 2 : mapVolumeLimit;
    if (!space(path, economy) || !safeFile(path) || !QFileInfo::exists(path))
        return false;
    qint64 remaining = limit - QFileInfo(path).size();
    for (const auto& suffix : sidecars) {
        if (!safeFile(path + suffix) || QFileInfo(path + suffix).size() > remaining)
            return false;
        remaining -= QFileInfo(path + suffix).size();
    }
    return remaining >= 0;
}

CacheAdmission admitCache(std::shared_ptr<QLockFile> lock, bool economy)
{
    const auto databaseLimit = economy ? mapCacheLimit / 2 : mapCacheLimit;
    const QString folder =
        economy ? QStringLiteral("openfreemap-economy") : QStringLiteral("openfreemap");
    if (!QSqlDatabase::isDriverAvailable("QSQLITE"))
        return {};
    const auto location = qEnvironmentVariable("GCS_MAP_STORAGE", "cache");
    if (location != "cache" && location != "data")
        return {};
    const auto root = QStandardPaths::writableLocation(
        location == "data" ? QStandardPaths::AppLocalDataLocation : QStandardPaths::CacheLocation);
    if (root.isEmpty() || !QDir(root).mkpath(folder))
        return {};
    const QDir directory(QDir(root).filePath(folder));
    const auto path = directory.filePath("tiles.sqlite");
    if (!space(path, economy) || !safeFile(path))
        return {};
    const bool first = !lock;
    if (first) {
        lock = std::make_shared<QLockFile>(directory.filePath("cache.lock"));
        lock->setStaleLockTime(0);
        if (!lock->tryLock(0))
            return {};
    }
    bool auxiliary = false;
    for (const auto& suffix : sidecars) {
        if (!safeFile(path + suffix))
            return {};
        auxiliary |= QFileInfo::exists(path + suffix);
    }
    const QFileInfo database(path);
    if (!database.exists() && auxiliary)
        return {};
    CacheAdmission result{path, lock, false, {}};
    if (!first) {
        if (database.exists() &&
            (database.size() > databaseLimit || !cacheWithinBudget(path, economy)))
            return {};
        return result;
    }
    if (database.exists() && !cacheWithinBudget(path, economy))
        return {};
    const auto check = checkDatabase(path, result.modified);
    if (check == Check::Unavailable)
        return {};
    if (check == Check::Damaged || database.size() > databaseLimit) {
        // Preserve one suspect file without overwrite. Never unlink sidecars or unknown files.
        if (auxiliary || !QFile::rename(path, path + ".rejected"))
            return {};
        result.recovered = true;
        result.modified.clear();
    }
    return result;
}
} // namespace gcs
