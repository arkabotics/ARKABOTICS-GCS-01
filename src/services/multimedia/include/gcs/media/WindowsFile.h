#pragma once

#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QStorageInfo>
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <fcntl.h>
#include <io.h>
#include <windows.h>

namespace gcs::video::win
{
enum class Access { Read, Create, Verify };

inline HANDLE handle(int descriptor)
{
    return reinterpret_cast<HANDLE>(_get_osfhandle(descriptor));
}

inline bool local(const QString& path)
{
    // No shares, alternate data streams, device paths or redirected directories.
    if (path.size() < 3 || path.mid(1, 2) != ":/" || path.indexOf(':', 2) != -1 ||
        path.contains(QChar::Null) || path.contains('\\'))
        return false;
    const auto root = QDir::toNativeSeparators(path.left(3)).toStdWString();
    const auto drive = GetDriveTypeW(root.c_str());
    if (drive != DRIVE_FIXED && drive != DRIVE_REMOVABLE)
        return false;
    const auto parent = QFileInfo(path).absolutePath();
    return QDir(parent).canonicalPath().compare(parent, Qt::CaseInsensitive) == 0 &&
           QStorageInfo(parent).fileSystemType().toUpper() == "NTFS";
}

inline QString identity(int descriptor)
{
    BY_HANDLE_FILE_INFORMATION info{};
    if (!GetFileInformationByHandle(handle(descriptor), &info) || info.nNumberOfLinks != 1 ||
        (info.dwFileAttributes & (FILE_ATTRIBUTE_REPARSE_POINT | FILE_ATTRIBUTE_DIRECTORY)))
        return {};
    return QStringLiteral("%1:%2:%3:%4:%5:%6:%7")
        .arg(info.dwVolumeSerialNumber)
        .arg(info.nFileIndexHigh)
        .arg(info.nFileIndexLow)
        .arg(info.nFileSizeHigh)
        .arg(info.nFileSizeLow)
        .arg(info.ftLastWriteTime.dwHighDateTime)
        .arg(info.ftLastWriteTime.dwLowDateTime);
}

// Qt owns the process CRT descriptor. The stock GStreamer fd elements borrow it.
// Keep the entire application and SDK on the same shared release UCRT, even when debugging.
inline bool open(QFile& file, const QString& path, Access access)
{
    if (!local(path))
        return false;
    const auto native = QDir::toNativeSeparators(path).toStdWString();
    const bool create = access == Access::Create;
    const auto os = CreateFileW(
        native.c_str(),
        GENERIC_READ | (create ? GENERIC_WRITE : 0) | (access == Access::Read ? 0 : DELETE),
        access == Access::Read ? FILE_SHARE_READ : 0, nullptr, create ? CREATE_NEW : OPEN_EXISTING,
        FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
    if (os == INVALID_HANDLE_VALUE)
        return false;
    const int fd = _open_osfhandle(reinterpret_cast<intptr_t>(os),
                                   _O_BINARY | _O_NOINHERIT | (create ? _O_RDWR : _O_RDONLY));
    if (fd < 0) {
        CloseHandle(os);
        return false;
    }
    if (identity(fd).isEmpty() ||
        !file.open(fd,
                   (create ? QIODevice::ReadWrite : QIODevice::ReadOnly) | QIODevice::Unbuffered,
                   QFileDevice::AutoCloseHandle)) {
        _close(fd);
        return false;
    }
    return true;
}
} // namespace gcs::video::win
