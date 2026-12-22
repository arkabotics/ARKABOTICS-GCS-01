#include "Catalog.h"
#include <QtCore/QCryptographicHash>
#include <QtCore/QDir>
#include <QtCore/QStorageInfo>

namespace gcs::library
{
QImage Posters::image(const QString& key)
{
    QMutexLocker lock(&lock_);
    const auto* found = cache_.object(key);
    return found ? *found : QImage{};
}
void Posters::add(const QString& key, const QImage& image)
{
    if (image.isNull() || image.sizeInBytes() > 384 * 216 * 4)
        return;
    QMutexLocker lock(&lock_);
    cache_.insert(key, new QImage(image));
}
void Posters::clear()
{
    QMutexLocker lock(&lock_);
    cache_.clear();
}

Library::Library(const QString& directory, QString data,
                 std::shared_ptr<const video::Backend> backend, bool managedFolder)
    : root_(QDir::cleanPath(directory)), data_(std::move(data)), managedFolder_(managedFolder),
      backend_(std::move(backend))
{
}

Reply Library::run(const Request& request, const std::stop_token& stop) const
{
    Reply reply;
    try {
        if ((request.task == Task::Browse || request.task == Task::Recover) && managedFolder_ &&
            QDir::isAbsolutePath(root_) && !QFileInfo::exists(root_)) {
            auto parent = QFileInfo(root_).absolutePath();
            while (!QFileInfo::exists(parent) && !QDir(parent).isRoot())
                parent = QFileInfo(parent).absolutePath();
            checkFolder(parent);
            const QStorageInfo volume(parent);
            reply.page.freeBytes = volume.bytesAvailable();
            reply.page.capacity = volume.bytesTotal();
            reply.notice = "The recording folder is created on the first confirmed recording.";
            return reply;
        }
        checkFolder(root_);
        Catalog catalog(root_);
        catalog.open(data_);
        const QDir folder(root_);
        if (request.task == Task::Recover) {
            reply.reviewCount = catalog.scan(stop, true);
            return reply;
        }
        if (request.task == Task::Publish) {
            catalog.publish(request.artifact);
            return reply;
        }
        if (request.task != Task::Browse) {
            const auto item = catalog.resolve(request.selected);
            const auto name = QString::fromStdString(item.name);
            switch (request.task) {
            case Task::Play:
                reply.playback = video::Clip{folder.filePath(name).toStdString(), item.identity};
                reply.durationMs = item.durationMs;
                return reply;
            case Task::Export:
                exportFile(root_, item, request.folder, stop);
                reply.notice = "Exported to " + QDir(request.folder).filePath(name);
                return reply;
            case Task::Remove:
                eraseFile(root_, item);
                catalog.forget(item);
                reply.notice = "Recording deleted";
                return reply;
            default:
                break;
            }
        }
        if (request.scan)
            reply.reviewCount = catalog.scan(stop, !request.deferPreviews);
        reply.page = catalog.page(request);
        const QStorageInfo storage(root_);
        if (storage.isValid() && storage.isReady()) {
            reply.page.freeBytes = storage.bytesAvailable();
            reply.page.capacity = storage.bytesTotal();
        }
        for (auto& item : reply.page.items) {
            if (stop.stop_requested())
                throw QStringLiteral("Scan cancelled.");
            const auto name = QString::fromStdString(item.name);
            const auto path = folder.filePath(name);
            if (!eligible(name) || item.identity.empty() ||
                revision(path).stamp.toStdString() != item.identity) {
                item.issue = "Missing, changed or unreadable";
                item.owned = false;
                continue;
            }
            const auto key = QCryptographicHash::hash(QByteArray::fromStdString(item.identity),
                                                      QCryptographicHash::Sha256)
                                 .toHex();
            if (posters_->image(QString::fromLatin1(key)).isNull()) {
                if (request.deferPreviews) {
                    item.issue = "Preview deferred during recording";
                    continue;
                }
                const auto probe = backend_->preview({path.toStdString(), item.identity});
                if (probe.error != video::Error::None || probe.image.isNull()) {
                    item.issue = probe.error == video::Error::MissingPlugin
                                     ? "Decoder unavailable"
                                     : "Damaged or unsupported video";
                    continue;
                }
                if (!item.owned) {
                    item.width = probe.width;
                    item.height = probe.height;
                    item.codec = probe.codec.toStdString();
                    item.durationMs = probe.duration.count();
                    catalog.inspected(item);
                }
                posters_->add(QString::fromLatin1(key), probe.image);
            }
            item.poster = key.toStdString();
        }
    } catch (const QString& error) {
        reply.error = error;
    } catch (...) {
        reply.error = "Library operation failed.";
    }
    return reply;
}
} // namespace gcs::library
