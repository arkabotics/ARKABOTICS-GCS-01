#pragma once
#include <QtCore/QCache>
#include <QtCore/QMutex>
#include <gcs/contracts/Library.h>
#include <gcs/domain/media/Capture.h>
#include <gcs/media/Backend.h>

namespace gcs::library
{
// Cache shared only with the window's image provider. Never hold this lock
// during decode, filesystem access or scene graph work.
class Posters final
{
public:
    [[nodiscard]] QImage image(const QString& key);
    void add(const QString& key, const QImage& image);
    void clear();

private:
    QMutex lock_;
    QCache<QString, QImage> cache_{12};
};

enum class Task : std::uint8_t { Browse, Publish, Play, Export, Remove, Recover };
struct Request {
    Task task{Task::Browse};
    bool scan{};
    bool deferPreviews{};
    int page{};
    Order order{};
    QString search;
    Item selected;
    QString folder;
    video::Artifact artifact;
};
struct Reply {
    Page page;
    QString error;
    QString notice;
    int reviewCount{};
    std::optional<video::Clip> playback;
    std::int64_t durationMs{};
};

// One worker invocation at a time, serialized by the composition adapter.
// SQL handles and native file operations never leave that invocation.
class Library final
{
public:
    Library(const QString& directory, QString data, std::shared_ptr<const video::Backend> backend,
            bool managedFolder = false);
    [[nodiscard]] Reply run(const Request& request, const std::stop_token& stop = {}) const;
    [[nodiscard]] std::shared_ptr<Posters> posters() const
    {
        return posters_;
    }

private:
    QString root_;
    QString data_;
    bool managedFolder_{};
    std::shared_ptr<const video::Backend> backend_;
    std::shared_ptr<Posters> posters_ = std::make_shared<Posters>();
};
} // namespace gcs::library
