#include <gcs/LiveController.h>
#include <gcs/application/media/CapturePolicy.h>
#include <gcs/media/GStreamer.h>

#include <QtConcurrent/QtConcurrentRun>
#include <QtCore/QCommandLineParser>
#include <QtCore/QDir>
#include <QtCore/QStandardPaths>
#include <QtQuick/QQuickWindow>

namespace gcs
{
void addVideoOptions(QCommandLineParser& parser)
{
    parser.addOptions(
        {{"video-file", "Open a trusted local WebM or MP4 instead of the test pattern.", "path"},
         {"video-camera", "Open an explicitly selected local V4L2 device.", "index"},
         {"video-dir", "Use an existing dedicated recording directory.", "absolute path"}});
}

std::optional<LiveOptions> videoOptions(const QCommandLineParser& parser)
{
    LiveOptions options;
    for (const auto* key : {"video-file", "video-camera", "video-dir"})
        if (parser.values(key).size() > 1)
            return {};
    if (parser.isSet("video-camera")) {
        bool ok{};
        const auto id = parser.value("video-camera").toUInt(&ok);
        if (!ok || parser.isSet("video-file"))
            return {};
        options.input = video::Camera{id};
    } else if (parser.isSet("video-file")) {
        options.input = video::Clip{parser.value("video-file").toStdString()};
    }
    if (!video::valid(options.input))
        return {};
    if (parser.isSet("video-dir")) {
        options.directory = parser.value("video-dir");
        if (!QDir::isAbsolutePath(options.directory) || options.directory.startsWith("//"))
            return {};
    } else {
        const auto movies = QStandardPaths::writableLocation(QStandardPaths::MoviesLocation);
        if (!movies.isEmpty())
            options.directory = movies + "/Arkabotics";
        options.createFolder = true;
    }
    return options;
}

LiveController::LiveController(LiveOptions options)
    : options_(std::move(options)), source_(options_.input), backend_(video::makeGStreamer()),
      session_(backend_, {}, {video::localOutput, video::webmWriter}, &playback_)
{
    // The long-lived preview wait must not starve the shared Qt pool on one-core devices.
    playback_.setMaxThreadCount(1);
    diskTimer_.setInterval(3000);
    connect(&diskTimer_, &QTimer::timeout, this, &LiveController::refresh);
    connect(&model_, &LiveModel::refreshRequested, this, &LiveController::refresh);
    connect(&inspection_, &QFutureWatcher<Inspection>::finished, this, [this] {
        inspecting_ = false;
        const auto result = inspection_.result();
        writer_ = result.writer;
        const bool low =
            result.bytes >= 0 && video::admit(static_cast<std::uint64_t>(result.bytes), 0,
                                              video::videoQuota) == video::Space::Denied;
        model_.storage(options_.directory, result.bytes, result.writer, low);
        checkShutdown();
    });
    connect(&session_, &video::Session::changed, this, &LiveController::present);
    connect(&session_, &video::Session::settled, this, &LiveController::checkShutdown);
    auto& recorder = session_.recorder();
    connect(&recorder, &video::Recorder::changed, this, &LiveController::updateCapture);
    connect(&recorder, &video::Recorder::published, &model_, &LiveModel::published);
    connect(&recorder, &video::Recorder::settled, this, &LiveController::refresh);
    connect(&model_, &LiveModel::startRequested, this, [this] {
        if (closing_ || !model_.running() || session_.recordingBusy() || !writer_.value_or(false) ||
            !model_.storageMessage().isEmpty() || !model_.sourceMessage().isEmpty())
            return;
        if (!session_.startRecording(
                {options_.directory.toStdString(), video::Profile::WebmVp8, options_.createFolder}))
            updateCapture();
    });
    connect(&model_, &LiveModel::stopRequested, &session_, &video::Session::stopRecording);
    connect(&model_, &LiveModel::retryRequested, this, [this] {
        if (session_.displayFailed()) {
            bind();
            present();
        } else if (model_.canRetry())
            select(source_);
    });
    connect(&model_, &LiveModel::patternRequested, this, [this] { select(video::TestPattern{}); });
    connect(&model_, &LiveModel::defaultRequested, this, [this] { select(options_.input); });
    connect(&model_, &LiveModel::playRequested, this, [this](int index) {
        const auto id = model_.clipId(index);
        if (!id.isEmpty())
            select(video::Clip{QDir(options_.directory).filePath(id + ".webm").toStdString()});
    });
    updateCapture();
}

bool LiveController::attach(QQuickWindow& window)
{
    auto* host = window.findChild<QQuickItem*>("pictureHost");
    if (!host || surface_)
        return false;
    auto* surface = new video::Surface(host);
    surface_ = surface;
    surface->setObjectName("liveSurface");
    const auto fit = [host, surface] { surface->setSize(host->size()); };
    fit();
    connect(host, &QQuickItem::widthChanged, surface, fit);
    connect(host, &QQuickItem::heightChanged, surface, fit);
    connect(host, &QQuickItem::visibleChanged, this, [this, host] {
        if (host->isVisible())
            refresh();
        else if (surface_)
            surface_->submit({});
    });
    connect(surface, &video::Surface::outputFailed, &session_, &video::Session::outputFailed,
            Qt::QueuedConnection);
    bind();
    refresh();
    select(source_);
    return true;
}

void LiveController::bind()
{
    session_.setDisplay([this](QImage image) {
        if (!surface_)
            return;
        if (image.isNull())
            surface_->submit({});
        else if (surface_->isVisible()) {
            const auto& f = session_.state().latest->format;
            surface_->submit(std::move(image), f.aspectWidth, f.aspectHeight);
        }
    });
}

void LiveController::select(video::Source source)
{
    if (closing_ || session_.recordingBusy())
        return;
    if (session_.displayFailed())
        bind();
    if (session_.select(source)) {
        source_ = std::move(source);
        present();
    }
}

void LiveController::present()
{
    const auto& state = session_.state();
    model_.present(source_, state, session_.displayFailed(),
                   state.latest && video::encodable(state.latest->format));
}

void LiveController::updateCapture()
{
    model_.capture(session_.recordingState(), session_.recordingBusy());
    if (!closing_ && session_.recordingBusy()) {
        if (!diskTimer_.isActive())
            diskTimer_.start();
    } else
        diskTimer_.stop();
}

void LiveController::refresh()
{
    if (closing_ || inspecting_)
        return;
    inspecting_ = true;
    inspection_.setFuture(
        QtConcurrent::run([backend = backend_, options = options_, writer = writer_] {
            try {
                const bool available = writer ? *writer : backend->inspect().webmRecording;
                return Inspection{available,
                                  video::diskAvailable(options.directory, options.createFolder)};
            } catch (...) {
                return Inspection{};
            }
        }));
}

void LiveController::shutdown()
{
    closing_ = true;
    diskTimer_.stop();
    session_.stop();
    checkShutdown();
}

void LiveController::checkShutdown()
{
    if (closing_ && !pending())
        emit settled();
}
} // namespace gcs
