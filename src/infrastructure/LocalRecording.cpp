#include <gcs/infrastructure/Csv.h>
#include <gcs/infrastructure/LocalRecording.h>

#include <string>

#include <QtCore/QDateTime>
#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QFileInfo>
#include <QtCore/QStorageInfo>
#ifdef Q_OS_WIN
#include <QtCore/qt_windows.h>
#endif

namespace gcs
{
namespace
{
bool supportedVolume(const QString& path)
{
#ifdef Q_OS_WIN
    if (path.size() < 3 || path.at(1) != ':' || path.at(2) != '/') {
        return false;
    }
    const auto root = QDir::toNativeSeparators(path.left(3)).toStdWString();
    return GetDriveTypeW(root.c_str()) == DRIVE_FIXED;
#else
    const auto type = QStorageInfo(path).fileSystemType();
    return type == "ext4" || type == "ext3" || type == "xfs" || type == "btrfs" ||
           type == "overlay" || type == "tmpfs" || type == "zfs";
#endif
}
} // namespace

Result<RecordingRows> readLocalRecording(const QString& path, const std::stop_token& stop)
{
    const auto local = QDir::fromNativeSeparators(path);
    if (local.isEmpty() || local.startsWith("//") || local.contains("://") ||
        local.startsWith(':')) {
        return Failure{Error::FileAccess};
    }
    const QFileInfo info(local);
    if (info.isSymLink() || !info.isFile() || !supportedVolume(info.canonicalFilePath())) {
        return Failure{Error::FileAccess};
    }
    QFile file(info.canonicalFilePath());
    if (!file.open(QIODevice::ReadOnly)) {
        return Failure{Error::FileAccess};
    }
    const auto size = file.size();
    if (size < 0 || size > static_cast<qint64>(maximumRecordingBytes)) {
        return Failure{Error::Capacity};
    }
    std::string bytes;
    bytes.reserve(static_cast<std::size_t>(size));
    while (!file.atEnd()) {
        if (stop.stop_requested()) {
            return Failure{Error::Cancelled};
        }
        const auto chunk = file.read(64 * 1024);
        if (chunk.isEmpty() || bytes.size() + static_cast<std::size_t>(chunk.size()) >
                                   static_cast<std::size_t>(size)) {
            return Failure{Error::FileAccess};
        }
        bytes.append(chunk.constData(), static_cast<std::size_t>(chunk.size()));
    }
    const QFileInfo after(local);
    if (bytes.size() != static_cast<std::size_t>(size) || file.error() != QFileDevice::NoError ||
        size != after.size() || info.lastModified() != after.lastModified() ||
        info.canonicalFilePath() != after.canonicalFilePath()) {
        return Failure{Error::FileAccess};
    }
    return parseRecordingCsv(bytes, stop);
}

} // namespace gcs
