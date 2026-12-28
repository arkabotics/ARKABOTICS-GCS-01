#pragma once
#include <QtCore/QSaveFile>

namespace gcs
{
// Publish a complete document atomically. Callers validate their own schema and path.
[[nodiscard]] inline bool writeSettingsFile(const QString& path, const QByteArray& bytes)
{
    QSaveFile file(path);
    file.setDirectWriteFallback(false);
    return file.open(QIODevice::WriteOnly) && file.write(bytes) == bytes.size() && file.commit();
}
} // namespace gcs
