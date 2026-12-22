#include "LocalSource.h"
#include <gcs/media/FileIdentity.h>
#ifdef Q_OS_WIN
#include <gcs/media/WindowsFile.h>
#endif

#include <QtCore/QFileInfo>
#include <QtCore/QStorageInfo>
#include <QtCore/QtEndian>
#include <bit>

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

namespace
{
// Demuxers can signal ordinary EOS on a short read. Check declared byte
// extents on the already-open handle, without reading compressed payloads.
Error checkWebm(QFile& file, qint64 length)
{
    qint64 offset = 0;
    for (const auto id : {0x1a45dfa3U, 0x18538067U}) {
        if (!file.seek(offset))
            return Error::SourceUnavailable;
        const auto header = file.read(12);
        if (header.size() < 5 || qFromBigEndian<quint32>(header.constData()) != id)
            return Error::UnsupportedFormat;
        const auto first = static_cast<unsigned char>(header[4]);
        if (!first)
            return Error::UnsupportedFormat;
        const int width = std::countl_zero(first) + 1;
        if (header.size() < 4 + width)
            return Error::Interrupted;
        quint64 size = first & (0xffU >> width);
        for (int i = 1; i < width; ++i)
            size = size * 256 + static_cast<unsigned char>(header[4 + i]);
        if (size == (quint64{1} << (7 * width)) - 1 || !size)
            return Error::UnsupportedFormat; // Unknown-length streams are not finalized clips.
        offset += 4 + width;
        if (size > static_cast<quint64>(length - offset))
            return id == 0x18538067U ? Error::Interrupted : Error::UnsupportedFormat;
        offset += static_cast<qint64>(size);
    }
    return offset == length ? Error::None : Error::UnsupportedFormat;
}

Error checkMp4(QFile& file, qint64 length)
{
    bool movie = false;
    bool media = false;
    qint64 offset = 0;
    for (int boxes = 0; offset < length && boxes < 4096; ++boxes) {
        if (!file.seek(offset))
            return Error::SourceUnavailable;
        const auto header = file.read(16);
        if (header.size() < 8)
            return Error::Interrupted;
        quint64 size = qFromBigEndian<quint32>(header.constData());
        const quint64 minimum = size == 1 ? 16 : 8;
        if (size == 1) {
            if (header.size() < 16)
                return Error::Interrupted;
            size = qFromBigEndian<quint64>(header.constData() + 8);
        }
        if (size < minimum)
            return Error::UnsupportedFormat;
        if (size > static_cast<quint64>(length - offset))
            return Error::Interrupted;
        const auto type = QByteArrayView(header).sliced(4, 4);
        movie |= type == "moov" && size > minimum;
        media |= type == "mdat" && size > minimum;
        offset += static_cast<qint64>(size);
    }
    return offset == length && movie && media ? Error::None : Error::UnsupportedFormat;
}
} // namespace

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
    if (!file_.open(fd, QIODevice::ReadOnly | QIODevice::Unbuffered,
                    QFileDevice::AutoCloseHandle)) {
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
#elif defined(Q_OS_WIN)
    if (std::holds_alternative<Camera>(source)) {
        input_ = Input::Camera;
        return Error::None;
    }
    const auto& clip = std::get<Clip>(source);
    const auto path = QFileInfo(QString::fromStdString(clip.localPath)).absoluteFilePath();
    if (!win::open(file_, path, win::Access::Read))
        return Error::SourceUnavailable;
    const auto id = win::identity(file_.handle());
    if (id.isEmpty() || (!clip.identity.empty() && id.toStdString() != clip.identity))
        return Error::SourceUnavailable;
    length_ = file_.size();
#else
    return Error::BackendUnavailable;
#endif
    if (length_ < 12 || length_ > 16LL * 1024 * 1024 * 1024)
        return Error::UnsupportedFormat;
    char prefix[12]{};
#ifdef Q_OS_LINUX
    if (::pread(fd, prefix, sizeof(prefix), 0) != sizeof(prefix))
#else
    if (file_.read(prefix, sizeof(prefix)) != sizeof(prefix) || !file_.seek(0))
#endif
        return Error::SourceUnavailable;
    const QByteArrayView bytes(prefix, sizeof(prefix));
    if (bytes.startsWith("\x1a\x45\xdf\xa3")) {
        input_ = Input::WebM;
    } else if (bytes.sliced(4, 4) == "ftyp") {
        input_ = Input::Mp4;
    } else {
        return Error::UnsupportedFormat;
    }
    const auto extent =
        input_ == Input::WebM ? checkWebm(file_, length_) : checkMp4(file_, length_);
    return file_.seek(0) ? extent : Error::SourceUnavailable;
}

bool LocalSource::unchanged() const
{
#ifdef Q_OS_LINUX
    if (file_.isOpen()) {
        struct stat current{};
        return !::fstat(descriptor(), &current) && current.st_size == length_ &&
               current.st_mtim.tv_sec == modifiedSeconds_ && current.st_mtim.tv_nsec == modifiedNs_;
    }
#elif defined(Q_OS_WIN)
    // The handle denies writes and deletes for the lifetime of the graph.
    if (file_.isOpen())
        return file_.size() == length_ && !win::identity(descriptor()).isEmpty();
#endif
    return true;
}
} // namespace gcs::video
