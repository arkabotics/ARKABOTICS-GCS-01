#include <QtConcurrent/QtConcurrentRun>
#include <QtCore/QDir>
#include <QtCore/QStandardPaths>
#include <QtQml/QQmlEngine>
#include <QtQuick/QQuickImageProvider>
#include <gcs/LibraryController.h>

namespace gcs
{
using library::Task;
namespace
{
class PosterProvider final : public QQuickImageProvider
{
public:
    explicit PosterProvider(std::shared_ptr<library::Posters> posters)
        : QQuickImageProvider(QQuickImageProvider::Image), posters_(std::move(posters))
    {
    }
    QImage requestImage(const QString& id, QSize* size, const QSize&) override
    {
        const auto result = posters_->image(id);
        if (size)
            *size = result.size();
        return result;
    }

private:
    std::shared_ptr<library::Posters> posters_;
};
} // namespace

LibraryController::LibraryController(LibraryModel& model, QString directory, QString data,
                                     bool managedFolder,
                                     std::shared_ptr<const video::Backend> backend)
    : model_(model), root_(std::move(directory))
{
    if (data.isEmpty())
        data = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    service_ = std::make_shared<library::Library>(root_, std::move(data), std::move(backend),
                                                  managedFolder);
    connect(&watcher_, &QFutureWatcher<library::Reply>::finished, this, &LibraryController::finish);
    connect(&model_, &LibraryModel::browseRequested, this,
            [this](const QString& search, int order, int page, bool scan, bool release) {
                if (closing_ || order < 0 || order > 3)
                    return;
                if ((!visible_ || scan) && model_.indexWarning().isEmpty())
                    model_.notify({});
                visible_ = true;
                release_ = release;
                browse_.search = search.left(128);
                browse_.order = static_cast<library::Order>(order);
                browse_.page = page;
                browse_.scan = scan || browse_.scan;
                query_ = true;
                pump();
            });
    connect(&model_, &LibraryModel::hidden, this, [this] {
        visible_ = false;
        query_ = false;
        if (active_ && task_ == Task::Browse)
            stop_.request_stop();
        model_.show({});
        if (release_ && !active_)
            service_->posters()->clear();
    });
    connect(&model_, &LibraryModel::playRequested, this,
            [this](const QString& key) { act(Task::Play, key); });
    connect(&model_, &LibraryModel::exportRequested, this,
            [this](const QString& key, const QString& path) { act(Task::Export, key, path); });
    connect(&model_, &LibraryModel::deleteConfirmed, this,
            [this](const QString& key) { act(Task::Remove, key); });
    // Metadata only. Reuse the serial library worker before ordinary page requests.
    library::Request recovery;
    recovery.task = Task::Recover;
    start(std::move(recovery));
}

void LibraryController::attach(QQmlEngine& engine)
{
    engine.addImageProvider("posters", new PosterProvider(service_->posters()));
}

bool LibraryController::changingFiles() const
{
    return active_ && (task_ == Task::Export || task_ == Task::Remove || task_ == Task::Play);
}

void LibraryController::viewing(const video::Source& source)
{
    if (const auto* clip = std::get_if<video::Clip>(&source))
        current_.emplace(*clip);
    else
        current_.reset();
}

void LibraryController::recording(bool active)
{
    if (recording_ == active)
        return;
    recording_ = active;
    if (visible_ && !closing_) {
        query_ = true;
        pump();
    }
}

void LibraryController::publish(const video::Artifact& file)
{
    if (publication_) {
        model_.publication(tr("Index busy. Refresh to discover the file."));
        return;
    }
    publication_ = file;
    pump();
}

void LibraryController::act(Task task, const QString& key, const QString& folder)
{
    if (closing_ || !visible_ || active_ || recording_)
        return;
    const auto selected = model_.find(key);
    if (!selected || (task == Task::Remove && !selected->owned)) {
        model_.notify(tr("Selection unavailable. Refresh the library."), true);
        return;
    }
    if (task == Task::Remove && current_ &&
        (current_->identity == selected->identity ||
         QDir::cleanPath(
             QDir::current().absoluteFilePath(QString::fromStdString(current_->localPath))) ==
             QDir(root_).absoluteFilePath(QString::fromStdString(selected->name)))) {
        model_.notify(tr("Switch away from this video before deleting it."), true);
        return;
    }
    library::Request request;
    request.task = task;
    request.selected = *selected;
    request.folder = folder;
    model_.notify({});
    start(std::move(request));
}

void LibraryController::start(library::Request request)
{
    active_ = true;
    task_ = request.task;
    reviewing_ = task_ == Task::Recover || (request.scan && !request.deferPreviews);
    stop_ = {};
    model_.progress(true);
    watcher_.setFuture(
        QtConcurrent::run([service = service_, job = std::move(request),
                           token = stop_.get_token()] { return service->run(job, token); }));
}

void LibraryController::pump()
{
    if (active_)
        return;
    if (publication_) {
        library::Request request;
        request.task = Task::Publish;
        request.artifact = std::move(*publication_);
        publication_.reset();
        start(std::move(request));
    } else if (!closing_ && query_ && visible_) {
        query_ = false;
        browse_.deferPreviews = recording_;
        start(browse_);
        browse_.scan = false;
    } else {
        model_.progress(false);
        if (!visible_ && release_)
            service_->posters()->clear();
        emit settled();
    }
}

void LibraryController::finish()
{
    const auto result = watcher_.result();
    const bool cancelled = stop_.stop_requested();
    active_ = false;
    if (task_ == Task::Publish) {
        model_.publication(result.error);
        query_ = visible_;
    } else if (!closing_ && !cancelled) {
        if (reviewing_)
            model_.recovery(result.reviewCount, result.error);
        if (task_ == Task::Recover) {
            pump();
            return;
        }
        if (!result.error.isEmpty()) {
            model_.notify(result.error, true);
            if (task_ == Task::Browse)
                model_.show({});
        } else if (task_ == Task::Browse) {
            if (!query_ && visible_) {
                if (!result.notice.isEmpty())
                    model_.notify(result.notice);
                model_.show(result.page);
            }
        } else if (result.playback && visible_) {
            emit openClip(*result.playback, result.durationMs);
        } else {
            model_.notify(result.notice);
            query_ = visible_;
            emit volumeChanged();
        }
    }
    pump();
}
void LibraryController::shutdown()
{
    closing_ = true;
    query_ = false;
    if (active_ && task_ != Task::Publish && task_ != Task::Remove)
        stop_.request_stop();
}
} // namespace gcs
