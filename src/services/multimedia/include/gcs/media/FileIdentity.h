#pragma once
#include <QtCore/QString>
#ifdef Q_OS_LINUX
#include <sys/stat.h>

namespace gcs::video
{
// Opaque revision shared by the publisher, catalog and local reader. Include ctime
// so replacing a file or restoring its old length and mtime revokes deletion rights.
inline QString fileIdentity(const struct stat& s)
{
    return QStringLiteral("%1:%2:%3:%4:%5:%6:%7")
        .arg(s.st_dev)
        .arg(s.st_ino)
        .arg(s.st_size)
        .arg(s.st_mtim.tv_sec)
        .arg(s.st_mtim.tv_nsec)
        .arg(s.st_ctim.tv_sec)
        .arg(s.st_ctim.tv_nsec);
}
} // namespace gcs::video
#endif
