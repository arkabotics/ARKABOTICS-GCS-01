#pragma once
#include <QtCore/QFutureWatcher>
#include <gcs/library/Library.h>
#include <gcs/presentation/LibraryModel.h>

class QQmlEngine;
namespace gcs
{
// GUI owner. At most one worker, one replacement page and one publication.
// Destructive actions are never queued behind a query or a recording.
class LibraryController final : public QObject
{
    Q_OBJECT
public:
    LibraryController(LibraryModel& model, QString directory, QString data, bool managedFolder,
                      std::shared_ptr<const video::Backend> backend);
    void attach(QQmlEngine& engine);
    void recording(bool active);
    void publish(const video::Artifact& file);
    void viewing(const video::Source& source);
    void shutdown();
    [[nodiscard]] bool pending() const
    {
        return active_ || publication_.has_value();
    }
    [[nodiscard]] bool changingFiles() const;
signals:
    void openClip(video::Clip clip, qint64 duration);
    void volumeChanged();
    void settled();

private:
    void act(library::Task task, const QString& key, const QString& folder = {});
    void start(library::Request request);
    void pump();
    void finish();
    LibraryModel& model_;
    QString root_;
    std::shared_ptr<library::Library> service_;
    QFutureWatcher<library::Reply> watcher_;
    std::stop_source stop_;
    library::Request browse_;
    std::optional<video::Artifact> publication_;
    std::optional<video::Clip> current_;
    library::Task task_{};
    bool active_{};
    bool reviewing_{};
    bool visible_{};
    bool query_{};
    bool recording_{};
    bool release_{};
    bool closing_{};
};
} // namespace gcs
