#include "LocalSource.h"
#include <gcs/media/FileIdentity.h>

#include <QtCore/QFileInfo>
#include <QtCore/QStorageInfo>

#ifdef Q_OS_LINUX
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/sysmacros.h>
#include <unistd.h>
#endif

namespace gcs::video
{
#ifdef Q_OS_LINUX
namespace
{
bool localVolume(const QString& path)
{
    const auto type = QStorageInfo(path).fileSystemType();
    return type == "ext4" || type == "ext3" || type == "xfs" || type == "btrfs" ||
           type == "overlay" || type == "tmpfs" || type == "zfs";
}
} // namespace
#endif

Error LocalSource::open(const Source& source)
{
    if (!valid(source))
        return Error::InvalidRequest;
    if (std::holds_alternative<TestPattern>(source))
        return Error::None;
#ifdef Q_OS_LINUX
    if (const auto* camera = std::get_if<Camera>(&source)) {
        input_ = Input::Camera;
        device_ = QStringLiteral("/dev/video%1").arg(camera->index);
        struct stat info{};
        if (::lstat(QFile::encodeName(device_).constData(), &info) != 0 || !S_ISCHR(info.st_mode) ||
            major(info.st_rdev) != 81)
            return Error::SourceUnavailable;
        return Error::None;
    }

    const QFileInfo info(QString::fromStdString(std::get<Clip>(source).localPath));
    const auto path = info.canonicalFilePath();
    if (info.isSymLink() || !info.isFile() || path.isEmpty() || !localVolume(path))
        return Error::SourceUnavailable;
    const int fd =
        ::open(QFile::encodeName(path).constData(), O_RDONLY | O_NONBLOCK | O_NOFOLLOW | O_CLOEXEC);
    if (fd < 0)
        return Error::SourceUnavailable;
    if (!file_.open(fd, QIODevice::ReadOnly, QFileDevice::AutoCloseHandle)) {
        ::close(fd);
        return Error::SourceUnavailable;
    }
    struct stat opened{};
    if (::fstat(fd, &opened) || !S_ISREG(opened.st_mode) ||
        QFileInfo(QStringLiteral("/proc/self/fd/%1").arg(fd)).canonicalFilePath() != path ||
        !localVolume(path))
        return Error::SourceUnavailable;
    const auto& expected = std::get<Clip>(source).identity;
    if (!expected.empty() && fileIdentity(opened).toStdString() != expected)
        return Error::SourceUnavailable;
    length_ = opened.st_size;
    modifiedNs_ = opened.st_mtim.tv_nsec;
    modifiedSeconds_ = opened.st_mtim.tv_sec;
    if (length_ < 12 || length_ > 16LL * 1024 * 1024 * 1024)
        return Error::UnsupportedFormat;
    char prefix[12]{};
    if (::pread(fd, prefix, sizeof(prefix), 0) != sizeof(prefix))
        return Error::SourceUnavailable;
    const QByteArrayView bytes(prefix, sizeof(prefix));
    if (bytes.startsWith("\x1a\x45\xdf\xa3")) {
        input_ = Input::WebM;
    } else if (bytes.sliced(4, 4) == "ftyp") {
        input_ = Input::Mp4;
    } else {
        return Error::UnsupportedFormat;
    }
    return Error::None;
#else
    return Error::BackendUnavailable;
#endif
}

bool LocalSource::unchanged() const
{
#ifdef Q_OS_LINUX
    if (file_.isOpen()) {
        struct stat current{};
        return !::fstat(descriptor(), &current) && current.st_size == length_ &&
               current.st_mtim.tv_sec == modifiedSeconds_ && current.st_mtim.tv_nsec == modifiedNs_;
    }
#endif
    return true;
}
} // namespace gcs::video
