#include <gcs/infrastructure/Preferences.h>

#include <QtCore/QCryptographicHash>
#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QFileInfo>
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>
#include <QtCore/QLockFile>
#include <QtCore/QSaveFile>

#include <utility>

namespace gcs
{
namespace
{
constexpr qint64 maxBytes = 64 * 1024;

std::string revision(const QByteArray& bytes)
{
    return QCryptographicHash::hash(bytes, QCryptographicHash::Sha256).toHex().toStdString();
}

QByteArray encode(const PerformanceSettings& value)
{
    const auto& c = value.custom;
    const QJsonObject custom{{"animations", c.animations},
                             {"translucent", c.translucent},
                             {"detailed", c.detailed},
                             {"keepPreview", c.keepPreview},
                             {"keepSetup", c.keepSetup},
                             {"powerSaving", c.powerSaving},
                             {"retention", static_cast<int>(c.retention)},
                             {"sampling", static_cast<int>(c.sampling)},
                             {"backend", static_cast<int>(c.backend)}};
    const auto profile = profileKey(value.profile);
    return QJsonDocument(QJsonObject{{"version", PerformanceSettings::schema},
                                     {"profile", QString::fromLatin1(profile.data())},
                                     {"custom", custom}})
        .toJson(QJsonDocument::Compact);
}

StoredSettings readDocument(const QString& path, QByteArray& bytes)
{
    const QFileInfo info(path);
    if (path.isEmpty() || info.isSymLink() || (info.exists() && !info.isFile())) {
        return {{}, StoreStatus::Unavailable, {}};
    }
    if (!info.exists()) {
        return {};
    }
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return {{}, StoreStatus::Unavailable, {}};
    }
    bytes = file.read(maxBytes + 1);
    if (bytes.size() > maxBytes) {
        return {{}, StoreStatus::TooLarge, {}};
    }
    if (file.error() != QFileDevice::NoError || bytes.size() != file.size()) {
        return {{}, StoreStatus::Unavailable, {}};
    }

    StoredSettings result{{}, StoreStatus::Invalid, revision(bytes)};
    const auto root = QJsonDocument::fromJson(bytes).object();
    const int version = root.value("version").toInt(-1);
    if (version > PerformanceSettings::schema) {
        result.status = StoreStatus::Newer;
        return result;
    }
    const auto profile = profileFromKey(root.value("profile").toString().toStdString());
    if (!profile) {
        return result;
    }
    if (version == 1 && root.size() == 2 && *profile != PerformanceProfile::Custom) {
        result.value.profile = *profile;
        result.status = StoreStatus::Migrated;
        return result;
    }

    const auto c = root.value("custom").toObject();
    if (version != PerformanceSettings::schema || root.size() != 3 || c.size() != 9) {
        return result;
    }
    for (const auto* key :
         {"animations", "translucent", "detailed", "keepPreview", "keepSetup", "powerSaving"}) {
        if (!c.value(key).isBool()) {
            return result;
        }
    }
    const int retention = c.value("retention").toInt(-1);
    const int sampling = c.value("sampling").toInt(-1);
    const int backend = c.value("backend").toInt(-1);
    // Validate before narrowing to the byte-sized domain enums.
    if (retention < 0 || retention > static_cast<int>(Retention::Scene) || sampling < 0 ||
        sampling > static_cast<int>(Sampling::OneSecond) || backend < 0 ||
        backend > static_cast<int>(Backend::Software)) {
        return result;
    }
    result.value = {*profile,
                    {c.value("animations").toBool(), c.value("translucent").toBool(),
                     c.value("detailed").toBool(), c.value("keepPreview").toBool(),
                     c.value("keepSetup").toBool(), c.value("powerSaving").toBool(),
                     static_cast<Retention>(retention), static_cast<Sampling>(sampling),
                     static_cast<Backend>(backend)}};
    result.status = StoreStatus::Ready;
    return result;
}
} // namespace

JsonSettings::JsonSettings(QString fileName) : path_(std::move(fileName)) {}

StoredSettings JsonSettings::load() const
{
    QByteArray bytes;
    return readDocument(path_, bytes);
}

StoredSettings JsonSettings::save(const PerformanceSettings& value,
                                  const std::string& expectedRevision, bool repair) const
{
    StoredSettings failed{{}, StoreStatus::Unavailable, {}};
    if (path_.isEmpty() || !valid(value) || !QDir().mkpath(QFileInfo(path_).absolutePath())) {
        return failed;
    }
    QLockFile lock(path_ + QStringLiteral(".lock"));
    if (!lock.tryLock(0)) {
        if (lock.error() != QLockFile::LockFailedError)
            return failed;
        return {{}, StoreStatus::Conflict, {}};
    }
    QByteArray original;
    auto current = readDocument(path_, original);
    if (current.status == StoreStatus::Unavailable || current.status == StoreStatus::TooLarge ||
        current.status == StoreStatus::Newer)
        return failed;
    if (current.revision != expectedRevision) {
        return {{}, StoreStatus::Conflict, {}};
    }
    if (current.status == StoreStatus::Invalid && repair && value == PerformanceSettings{}) {
        // Preserve the exact bytes once. Never overwrite a different damaged document.
        const auto backup = path_ + QStringLiteral(".invalid");
        if (QFileInfo::exists(backup)) {
            QByteArray previous;
            const auto copy = readDocument(backup, previous);
            if (copy.status != StoreStatus::Invalid || previous != original) {
                return failed;
            }
        } else {
            QFile copy(backup);
            if (!copy.open(QIODevice::WriteOnly | QIODevice::NewOnly) ||
                copy.write(original) != original.size() || !copy.flush()) {
                return failed;
            }
        }
    } else if (current.status != StoreStatus::Ready && current.status != StoreStatus::Missing &&
               current.status != StoreStatus::Migrated) {
        return failed;
    }
    if (current.status == StoreStatus::Ready && current.value == value) {
        return current;
    }
    QSaveFile file(path_);
    file.setDirectWriteFallback(false);
    const auto bytes = encode(value);
    if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size() || !file.commit()) {
        return failed;
    }
    return {value, StoreStatus::Ready, revision(bytes)};
}
} // namespace gcs
