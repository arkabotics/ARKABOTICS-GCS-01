#include "Catalog.h"
#include <QtCore/QDateTime>
#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QFileInfo>
#include <QtCore/QStorageInfo>
#include <QtCore/QTemporaryFile>
#include <QtCore/QUuid>
#include <gcs/media/FileIdentity.h>
#ifdef Q_OS_WIN
#include <gcs/media/WindowsFile.h>
#endif
#ifdef Q_OS_LINUX
#include <fcntl.h>
#include <sys/file.h>
#include <unistd.h>
#endif

namespace gcs::library
{
bool eligible(const QString& name)
{
    return name.size() > 4 && name.size() <= 255 && !name.startsWith('.') && !name.contains('/') &&
           !name.contains('\\') && !name.contains(':') && !name.contains(QChar::Null) &&
           !name.contains('\n') && !name.contains('\r') &&
           (name.endsWith(".webm", Qt::CaseInsensitive) ||
            name.endsWith(".mp4", Qt::CaseInsensitive));
}

void checkFolder(const QString& path)
{
    const QDir dir(path);
#ifdef Q_OS_WIN
    if (dir.isRoot() || !dir.isReadable() || !video::win::local(dir.filePath("check")))
        throw QStringLiteral("Choose a readable local NTFS folder.");
#else
    if (path.isEmpty() || !dir.isAbsolute() || dir.isRoot() || dir.canonicalPath() != path ||
        !dir.isReadable() || !QFileInfo(path).isExecutable())
        throw QStringLiteral("Folder unavailable. Check the location and permissions.");
    const auto fs = QStorageInfo(path).fileSystemType();
    if (fs != "ext4" && fs != "ext3" && fs != "xfs" && fs != "btrfs" && fs != "overlay" &&
        fs != "tmpfs" && fs != "zfs")
        throw QStringLiteral("Unsupported local volume.");
#endif
}

#ifdef Q_OS_LINUX
Revision revision(const QString& path)
{
    struct stat s{};
    if (::lstat(QFile::encodeName(path).constData(), &s) || !S_ISREG(s.st_mode) ||
        s.st_nlink != 1 || !(s.st_mode & (S_IRUSR | S_IRGRP | S_IROTH)) ||
        !QFileInfo(path).isReadable())
        return {};
    return {video::fileIdentity(s), s.st_size,
            s.st_mtim.tv_sec * 1000 + s.st_mtim.tv_nsec / 1000000};
}

namespace
{
void openVerified(QFile& input, const QString& path, const Item& item)
{
    if (!eligible(QString::fromStdString(item.name)) || item.identity.empty())
        throw QStringLiteral("Invalid library selection.");
    const int fd =
        ::open(QFile::encodeName(path).constData(), O_RDONLY | O_NONBLOCK | O_NOFOLLOW | O_CLOEXEC);
    if (fd < 0 || !input.open(fd, QIODevice::ReadOnly, QFileDevice::AutoCloseHandle)) {
        if (fd >= 0)
            ::close(fd);
        throw QStringLiteral("Cannot read the selected video.");
    }
    struct stat s{};
    if (::fstat(fd, &s) || !S_ISREG(s.st_mode) || s.st_nlink != 1 ||
        video::fileIdentity(s).toStdString() != item.identity)
        throw QStringLiteral("File changed. Refresh the library.");
}
} // namespace

void eraseFile(const QString& root, const Item& item)
{
    if (!item.owned)
        throw QStringLiteral("Only verified recordings can be deleted.");
    const auto name = QString::fromStdString(item.name);
    const QUuid id(name.chopped(5));
    if (id.isNull() || id.toString(QUuid::WithoutBraces) + ".webm" != name)
        throw QStringLiteral("Invalid recording identity.");
    const auto path = QDir(root).filePath(name);
    QFile input, directory;
    openVerified(input, path, item);
    const int fd = ::open(QFile::encodeName(root).constData(),
                          O_DIRECTORY | O_RDONLY | O_NOFOLLOW | O_CLOEXEC);
    if (fd < 0 || !directory.open(fd, QIODevice::ReadOnly, QFileDevice::AutoCloseHandle)) {
        if (fd >= 0)
            ::close(fd);
        throw QStringLiteral("Cannot access the recording folder.");
    }
    if (::flock(fd, LOCK_EX | LOCK_NB))
        throw QStringLiteral("Recording storage in use. Try again later.");
    const auto from = QFile::encodeName(name);
    const auto staged = QUuid::createUuid().toString(QUuid::WithoutBraces).toLatin1() + ".removing";
    struct stat expected{}, moved{};
    if (::fstatat(fd, from.constData(), &expected, AT_SYMLINK_NOFOLLOW) ||
        video::fileIdentity(expected).toStdString() != item.identity ||
        ::renameat2(fd, from.constData(), fd, staged.constData(), RENAME_NOREPLACE))
        throw QStringLiteral("Cannot delete. Check folder access and refresh.");
    // Move first so a replacement at the public name cannot be unlinked.
    // Rename changes ctime. Compare the still-open inode and its content revision.
    if (::fstatat(fd, staged.constData(), &moved, AT_SYMLINK_NOFOLLOW) ||
        moved.st_dev != expected.st_dev || moved.st_ino != expected.st_ino || moved.st_nlink != 1 ||
        moved.st_size != expected.st_size || moved.st_mtim.tv_sec != expected.st_mtim.tv_sec ||
        moved.st_mtim.tv_nsec != expected.st_mtim.tv_nsec ||
        ::unlinkat(fd, staged.constData(), 0)) {
        if (::renameat2(fd, staged.constData(), fd, from.constData(), RENAME_NOREPLACE))
            throw QStringLiteral("Delete interrupted. Recover %1 manually.")
                .arg(QString::fromLatin1(staged));
        throw QStringLiteral("Delete cancelled. File changed or access denied.");
    }
    if (::fsync(fd))
        throw QStringLiteral("Deletion could not be confirmed. Refresh the library.");
}

void exportFile(const QString& root, const Item& item, const QString& folder,
                const std::stop_token& stop)
{
    checkFolder(folder);
    if (root == folder)
        throw QStringLiteral("Choose a different export folder.");
    const auto name = QString::fromStdString(item.name);
    QFile input;
    openVerified(input, QDir(root).filePath(name), item);
    if (QStorageInfo(folder).bytesAvailable() < item.bytes + 64 * 1024 * 1024)
        throw QStringLiteral("Insufficient export space.");
    QTemporaryFile staging(QDir(folder).filePath(".gcs-export-XXXXXX"));
    if (!staging.open())
        throw QStringLiteral("Cannot create export. Check folder permissions.");
    const auto temp = QFile::encodeName(staging.fileName());
    QByteArray block(256 * 1024, Qt::Uninitialized);
    qint64 remaining = item.bytes;
    while (remaining > 0) {
        if (stop.stop_requested())
            throw QStringLiteral("Export cancelled.");
        const auto count = input.read(block.data(), std::min<qint64>(remaining, block.size()));
        if (count <= 0 || staging.write(block.constData(), count) != count)
            throw QStringLiteral("Export failed while copying video.");
        remaining -= count;
    }
    struct stat after{}, written{};
    if (!staging.flush() || ::fsync(staging.handle()) || ::fstat(staging.handle(), &written) ||
        written.st_size != item.bytes || ::fstat(input.handle(), &after) ||
        video::fileIdentity(after).toStdString() != item.identity || stop.stop_requested())
        throw QStringLiteral("Export interrupted or file changed.");
    const auto target = QFile::encodeName(QDir(folder).filePath(name));
    if (::renameat2(AT_FDCWD, temp.constData(), AT_FDCWD, target.constData(), RENAME_NOREPLACE))
        throw QStringLiteral("Export failed. Check access or an existing filename.");
    staging.setAutoRemove(false);
    const int directory = ::open(QFile::encodeName(folder).constData(),
                                 O_DIRECTORY | O_RDONLY | O_NOFOLLOW | O_CLOEXEC);
    if (directory < 0)
        throw QStringLiteral("Export exists but directory access failed. Inspect the destination.");
    const bool synced = ::fsync(directory) == 0;
    if (::close(directory) != 0 || !synced)
        throw QStringLiteral("Export durability uncertain. Inspect the destination.");
}
#else
Revision revision(const QString& path)
{
#ifdef Q_OS_WIN
    QFile input;
    if (video::win::open(input, path, video::win::Access::Read))
        return {video::win::identity(input.handle()), input.size(),
                QFileInfo(path).lastModified().toMSecsSinceEpoch()};
#else
    Q_UNUSED(path)
#endif
    return {};
}
void eraseFile(const QString&, const Item&)
{
    throw QStringLiteral("Delete unavailable on this platform.");
}
void exportFile(const QString&, const Item&, const QString&, const std::stop_token&)
{
    throw QStringLiteral("Export unavailable on this platform.");
}
#endif
} // namespace gcs::library
