#include <gcs/infrastructure/EventStore.h>
#ifdef GCS_EVENT_SQL
#include <QtCore/QDir>
#include <QtCore/QStorageInfo>
#include <QtCore/QUuid>
#include <QtCore/QVariant>
#include <QtSql/QSqlDatabase>
#include <QtSql/QSqlError>
#include <QtSql/QSqlQuery>
#include <algorithm>

namespace gcs
{
namespace
{
std::optional<Events> transact(QSqlDatabase& db, const Events& batch)
{
    QSqlQuery q(db);
    if (!q.exec("PRAGMA user_version") || !q.next())
        return {};
    const int version = q.value(0).toInt();
    if (version != 0 && version != 1)
        return {};
    if (!q.exec("PRAGMA page_size") || !q.next())
        return {};
    const int page = q.value(0).toInt();
    if (page <= 0 || !q.exec(QString("PRAGMA max_page_count=%1").arg(1048576 / page)) ||
        !q.next() || q.value(0).toInt() > 1048576 / page)
        return {};
    q.finish();
    if (!db.transaction())
        return {};
    if (version == 0 &&
        (!q.exec("CREATE TABLE events(id INTEGER PRIMARY KEY, utc INTEGER NOT NULL, level INTEGER "
                 "NOT NULL, category INTEGER NOT NULL, code INTEGER NOT NULL, elapsed INTEGER)") ||
         !q.exec("PRAGMA user_version=1")))
        return {};
    Events result;
    if (batch.empty()) {
        if (!q.exec(
                QString(
                    "SELECT utc,level,category,code,elapsed FROM events ORDER BY id DESC LIMIT %1")
                    .arg(retainedEvents)))
            return {};
        while (q.next()) {
            HistoricalEvent e;
            const auto code = q.value(3).toUInt();
            if (code > static_cast<unsigned>(EventCode::LogResumed) || q.value(1).toUInt() > 2 ||
                q.value(2).toUInt() > 3)
                return {};
            e.recordedAt = UtcTime{Milliseconds(q.value(0).toLongLong())};
            e.severity = static_cast<Severity>(q.value(1).toUInt());
            e.subsystem = static_cast<Subsystem>(q.value(2).toUInt());
            e.code = code;
            if (!q.value(4).isNull())
                e.sessionTime = Milliseconds(q.value(4).toLongLong());
            result.push_back(e);
        }
        if (q.lastError().isValid())
            return {};
        std::reverse(result.begin(), result.end());
    } else {
        if (batch.size() > 64 ||
            !q.prepare("INSERT INTO events(utc,level,category,code,elapsed) VALUES(?,?,?,?,?)"))
            return {};
        for (const auto& entry : batch) {
            q.bindValue(0, static_cast<qint64>(entry.recordedAt.time_since_epoch().count()));
            q.bindValue(1, static_cast<int>(entry.severity));
            q.bindValue(2, static_cast<int>(entry.subsystem));
            q.bindValue(3, entry.code);
            q.bindValue(4, entry.sessionTime
                               ? QVariant(static_cast<qint64>(entry.sessionTime->count()))
                               : QVariant{});
            if (!q.exec())
                return {};
        }
        if (!q.exec(QString("DELETE FROM events WHERE id IN (SELECT id FROM events ORDER BY id "
                            "DESC LIMIT -1 OFFSET %1)")
                        .arg(retainedEvents)))
            return {};
    }
    q.finish();
    if (!db.commit())
        return {};
    return result;
}
} // namespace

EventStore localEvents(QString directory)
{
    return [directory = std::move(directory)](const Events& batch) -> std::optional<Events> {
        if (directory.isEmpty() || !QDir().mkpath(directory) ||
            QStorageInfo(directory).bytesAvailable() < 3 * 1024 * 1024 ||
            !QSqlDatabase::isDriverAvailable("QSQLITE"))
            return {};
        const auto path = QDir(directory).filePath("events.sqlite");
        const QFileInfo info(path);
        if (info.isSymLink() || (info.exists() && (!info.isFile() || info.size() > 1048576)))
            return {};
        const auto name = QUuid::createUuid().toString();
        std::optional<Events> result;
        {
            auto db = QSqlDatabase::addDatabase("QSQLITE", name);
            db.setConnectOptions("QSQLITE_BUSY_TIMEOUT=500");
            db.setDatabaseName(path);
            if (db.open()) {
                result = transact(db, batch);
                if (!result)
                    db.rollback();
                db.close();
            }
        }
        QSqlDatabase::removeDatabase(name);
        return result;
    };
}
} // namespace gcs
#else
namespace gcs
{
EventStore localEvents(QString)
{
    return {};
}
} // namespace gcs
#endif
