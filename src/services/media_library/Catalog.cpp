#include "Catalog.h"
#include <QtCore/QCryptographicHash>
#include <QtCore/QDateTime>
#include <QtCore/QDirIterator>
#include <QtCore/QSet>
#include <QtCore/QUuid>
#include <QtSql/QSqlError>
#include <QtSql/QSqlQuery>
#include <algorithm>

namespace gcs::library
{
namespace
{
QSqlQuery sql(const QSqlDatabase& db, const QString& statement, const QVariantList& values = {})
{
    QSqlQuery query(db);
    query.setForwardOnly(true);
    if (!query.prepare(statement))
        throw QStringLiteral("Cannot read the media index. Check the database.");
    for (const auto& value : values)
        query.addBindValue(value);
    if (!query.exec())
        throw QStringLiteral("Media index unavailable. Check access, free space and locks.");
    return query;
}

int number(QSqlQuery query)
{
    if (!query.next())
        throw QStringLiteral("Media index count unavailable.");
    return query.value(0).toInt();
}

const auto fields = QStringLiteral("name,stamp,ts,bytes,duration,width,height,codec,owned");
Item entry(const QSqlQuery& q)
{
    Item item;
    item.name = q.value(0).toString().toStdString();
    item.identity = q.value(1).toString().toStdString();
    item.utcMs = q.value(2).toLongLong();
    item.bytes = q.value(3).toLongLong();
    item.durationMs = q.value(4).toLongLong();
    item.width = q.value(5).toInt();
    item.height = q.value(6).toInt();
    item.codec = q.value(7).toString().toStdString();
    item.owned = q.value(8).toBool();
    return item;
}
} // namespace

Catalog::Catalog(const QString& root)
    : root_(root),
      scope_(QString::fromLatin1(
          QCryptographicHash::hash(root.toUtf8(), QCryptographicHash::Sha256).toHex())),
      connection_(QUuid::createUuid().toString())
{
}

Catalog::~Catalog()
{
    if (db_.isOpen())
        db_.close();
    db_ = {};
    if (QSqlDatabase::contains(connection_))
        QSqlDatabase::removeDatabase(connection_);
}

void Catalog::open(const QString& data)
{
    if (data.isEmpty() || !QDir::isAbsolutePath(data) || !QDir().mkpath(data))
        throw QStringLiteral("Cannot open the application data folder.");
    if (!QSqlDatabase::isDriverAvailable("QSQLITE"))
        throw QStringLiteral("Qt SQLite driver unavailable.");
    db_ = QSqlDatabase::addDatabase("QSQLITE", connection_);
    db_.setDatabaseName(QDir(data).filePath("recordings-v1.sqlite"));
    db_.setConnectOptions("QSQLITE_BUSY_TIMEOUT=500");
    if (!db_.open())
        throw QStringLiteral("Media index unavailable. Check write permissions.");
    const int size = number(sql(db_, "PRAGMA page_size"));
    if (size <= 0 ||
        number(sql(db_, "PRAGMA max_page_count=" + QString::number(30 * 1024 * 1024 / size))) >
            30 * 1024 * 1024 / size)
        throw QStringLiteral("Media index size limit reached.");
    sql(db_, "PRAGMA cache_size=-1024");
    sql(db_,
        "CREATE TABLE IF NOT EXISTS clips(scope TEXT,name TEXT,stamp TEXT,ts INTEGER,bytes INTEGER,"
        "duration INTEGER,width INTEGER,height INTEGER,codec TEXT,owned INTEGER, PRIMARY "
        "KEY(scope,name)) WITHOUT ROWID");
    // A review row is an observation, never a publication receipt. A rollback
    // leaves the previous complete inventory intact, even on detached volumes.
    sql(db_, "CREATE TABLE IF NOT EXISTS recovery(scope TEXT,name TEXT,stamp TEXT,bytes INTEGER,"
             "reason TEXT, PRIMARY KEY(scope,name)) WITHOUT ROWID");
    sql(db_, "CREATE INDEX IF NOT EXISTS chronology ON clips(scope,ts DESC,name)");
}

void Catalog::upsert(const QString& name, const Revision& rev, const video::Artifact* artifact)
{
    const auto time = artifact ? QDateTime::fromString(QString::fromStdString(artifact->createdUtc),
                                                       Qt::ISODateWithMs)
                                     .toMSecsSinceEpoch()
                               : rev.modified;
    const qint64 duration =
        artifact ? std::chrono::ceil<std::chrono::milliseconds>(artifact->duration).count() : 0;
    sql(db_,
        "INSERT INTO clips(scope,name,stamp,ts,bytes,duration,width,height,codec,owned)"
        " VALUES(?,?,?,?,?,?,?,?,?,?) ON CONFLICT(scope,name) DO UPDATE SET "
        "stamp=excluded.stamp,ts=excluded.ts,bytes=excluded.bytes,duration=excluded.duration,"
        "width=excluded.width,height=excluded.height,codec=excluded.codec,owned=excluded.owned",
        {scope_, name, rev.stamp, time, rev.size, duration, artifact ? artifact->source.width : 0,
         artifact ? artifact->source.height : 0, artifact ? "VP8" : "", artifact != nullptr});
}

void Catalog::publish(const video::Artifact& artifact)
{
    const auto id = QString::fromStdString(artifact.id);
    const auto name = id + ".webm";
    if (QUuid(id).isNull() || QUuid(id).toString(QUuid::WithoutBraces) != id ||
        artifact.identity.empty())
        throw QStringLiteral("File ownership could not be verified.");
    const auto rev = revision(QDir(root_).filePath(name));
    if (rev.stamp.toStdString() != artifact.identity || rev.size <= 0 ||
        static_cast<std::uint64_t>(rev.size) != artifact.bytes)
        throw QStringLiteral("Published file has changed.");
    sql(db_, "BEGIN IMMEDIATE");
    if (number(sql(db_, "SELECT count(*) FROM clips")) >= maxItems &&
        !number(sql(db_, "SELECT count(*) FROM clips WHERE scope=? AND name=?", {scope_, name})))
        throw QStringLiteral("Media index full.");
    upsert(name, rev, &artifact);
    sql(db_, "DELETE FROM recovery WHERE scope=? AND name=?", {scope_, name});
    sql(db_, "COMMIT");
}

int Catalog::scan(const std::stop_token& stop, bool review)
{
    // One bounded pass. Never infer ownership from a filename, codec or extension.
    sql(db_, "BEGIN IMMEDIATE");
    int count = number(sql(db_, "SELECT count(*) FROM clips"));
    int pending = 0;
    if (review)
        sql(db_, "DELETE FROM recovery WHERE scope=?", {scope_});
    QHash<QString, QString> known;
    QSet<QString> protectedNames;
    auto rows = sql(db_, "SELECT name,stamp,owned FROM clips WHERE scope=?", {scope_});
    while (rows.next()) {
        const auto key = rows.value(0).toString();
        known.insert(key, rows.value(1).toString());
        if (rows.value(2).toBool())
            protectedNames.insert(key);
    }
    if (rows.lastError().isValid())
        throw QStringLiteral("Media index read failed.");
    rows.finish();
    QDirIterator files(root_, QDir::Files | QDir::NoSymLinks | QDir::NoDotAndDotDot);
    // At the row ceiling, new names may replace vanished external references.
    // Defer those inserts until absence has been established for this scan.
    QStringList deferred;
    int visited = 0;
    while (files.hasNext()) {
        if (stop.stop_requested())
            throw QStringLiteral("Scan cancelled.");
        if (++visited > maxItems)
            throw QStringLiteral("Folder exceeds the 10,000 file limit.");
        files.next();
        const auto name = files.fileName();
        const auto stem = files.fileInfo().completeBaseName();
        const QUuid key(stem);
        const bool candidate =
            review && !key.isNull() && key.toString(QUuid::WithoutBraces) == stem &&
            (name.endsWith(".partial") || name.endsWith(".removing") || name.endsWith(".webm"));
        if (!candidate && !eligible(name))
            continue;
        const auto rev = revision(files.filePath());
        if (candidate && !(protectedNames.contains(name) && !rev.stamp.isEmpty() &&
                           rev.stamp == known.value(name))) {
            const auto reason = name.endsWith(".webm")       ? "publication-uncertain"
                                : name.endsWith(".removing") ? "removal-uncertain"
                                                             : "unfinished";
            sql(db_, "INSERT INTO recovery(scope,name,stamp,bytes,reason) VALUES(?,?,?,?,?)",
                {scope_, name, rev.stamp, rev.size, QString::fromLatin1(reason)});
            ++pending;
        }
        if (!eligible(name))
            continue;
        const bool exists = known.contains(name);
        const auto old = known.take(name);
        if (exists && (rev.stamp.isEmpty() || rev.stamp == old))
            continue;
        if (!exists && count >= maxItems) {
            deferred.append(name);
            continue;
        }
        upsert(name, rev);
        if (!exists)
            ++count;
    }
    // Missing managed files remain visible. Drop vanished external references only.
    for (auto it = known.cbegin(); it != known.cend(); ++it)
        if (!protectedNames.contains(it.key())) {
            if (stop.stop_requested())
                throw QStringLiteral("Scan cancelled.");
            sql(db_, "DELETE FROM clips WHERE scope=? AND name=?", {scope_, it.key()});
            --count;
        }
    if (deferred.size() > maxItems - count)
        throw QStringLiteral("Media index full.");
    for (const auto& name : std::as_const(deferred)) {
        if (stop.stop_requested())
            throw QStringLiteral("Scan cancelled.");
        upsert(name, revision(QDir(root_).filePath(name)));
    }
    if (stop.stop_requested())
        throw QStringLiteral("Scan cancelled.");
    sql(db_, "COMMIT");
    return pending;
}

Page Catalog::page(const Request& request) const
{
    Page result;
    QString order = "ts DESC,name";
    switch (request.order) {
    case Order::Oldest:
        order = "ts,name";
        break;
    case Order::Largest:
        order = "bytes DESC,name";
        break;
    case Order::Name:
        order = "name COLLATE NOCASE,name";
        break;
    case Order::Newest:
        break;
    }
    QString filter = " WHERE scope=?";
    QVariantList args{scope_};
    if (!request.search.trimmed().isEmpty()) {
        filter +=
            " AND (instr(lower(name),lower(?)) OR instr(date(ts/1000,'unixepoch','localtime'),?))";
        auto needle = request.search.trimmed().left(128);
        args << needle << needle;
    }
    result.total = number(sql(db_, "SELECT count(*) FROM clips" + filter, args));
    result.index = std::clamp(request.page, 0, std::max(0, (result.total - 1) / pageSize));
    args << pageSize << result.index * pageSize;
    auto rows = sql(db_,
                    "SELECT " + fields + " FROM clips" + filter + " ORDER BY " + order +
                        " LIMIT ? OFFSET ?",
                    args);
    while (rows.next())
        result.items.push_back(entry(rows));
    if (rows.lastError().isValid())
        throw QStringLiteral("Media index read failed.");
    return result;
}

Item Catalog::resolve(const Item& selection) const
{
    const auto name = QString::fromStdString(selection.name);
    auto query = sql(db_, "SELECT " + fields + " FROM clips WHERE scope=? AND name=? AND stamp=?",
                     {scope_, name, QString::fromStdString(selection.identity)});
    if (!eligible(name) || selection.identity.empty() || !query.next() ||
        revision(QDir(root_).filePath(name)).stamp.toStdString() != selection.identity)
        throw QStringLiteral("File changed, missing or unreadable. Refresh the library.");
    return entry(query);
}

void Catalog::inspected(const Item& item)
{
    sql(db_,
        "UPDATE clips SET width=?,height=?,duration=?,codec=? WHERE scope=? AND name=? AND stamp=?",
        {item.width, item.height, static_cast<qint64>(item.durationMs),
         QString::fromStdString(item.codec), scope_, QString::fromStdString(item.name),
         QString::fromStdString(item.identity)});
}

void Catalog::forget(const Item& item)
{
    sql(db_, "DELETE FROM clips WHERE scope=? AND name=? AND stamp=?",
        {scope_, QString::fromStdString(item.name), QString::fromStdString(item.identity)});
}
} // namespace gcs::library
