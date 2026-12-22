#include <gcs/LiveController.h>
#include <gcs/application/media/CapturePolicy.h>
#include <gcs/media/GStreamer.h>

#include <QtConcurrent/QtConcurrentRun>
#include <QtCore/QCommandLineParser>
#include <QtCore/QDir>
#include <QtCore/QStandardPaths>
#include <QtQml/QQmlEngine>
#include <QtQuick/QQuickWindow>

namespace gcs
{
void addVideoOptions(QCommandLineParser& parser)
{
    parser.addOptions(
        {{"video-rtsp", "Anonymous RTSP/H.264 endpoint without secrets.", "endpoint"},
         {"video-file", "Open a trusted local WebM or MP4 instead of the test pattern.", "path"},
         {"video-camera", "Open an explicitly selected local camera device.", "index"},
         {"video-dir", "Use an existing dedicated recording directory.", "absolute path"}});
}

std::optional<LiveOptions> videoOptions(const QCommandLineParser& parser)
{
    LiveOptions options;
    for (const auto* key : {"video-file", "video-camera", "video-rtsp", "video-dir"})
        if (parser.values(key).size() > 1)
            return {};
    if (parser.isSet("video-rtsp")) {
        if (parser.isSet("video-file") || parser.isSet("video-camera"))
            return {};
        options.input = video::Network{parser.value("video-rtsp").toStdString()};
    } else if (parser.isSet("video-camera")) {
        bool ok{};
        const auto id = parser.value("video-camera").toUInt(&ok);
        if (!ok || parser.isSet("video-file"))
            return {};
        options.input = video::Camera{id};
    } else if (parser.isSet("video-file")) {
        options.input =
            video::Clip{QDir::fromNativeSeparators(parser.value("video-file")).toStdString()};
    }
    if (!video::valid(options.input))
        return {};
    if (parser.isSet("video-dir")) {
        options.directory = QDir::fromNativeSeparators(parser.value("video-dir"));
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
      library_(*model_.library(), options_.directory, options_.catalogData, options_.createFolder,
               backend_),
      session_(backend_, {}, {video::localOutput, video::webmWriter}, &playback_),
      diagnostics_(model_, session_, options_.directory, options_.createFolder,
                   options_.catalogData)
{
    // The long-lived preview wait must not starve the shared Qt pool on one-core devices.
    playback_.setMaxThreadCount(1);
    connect(&diagnostics_, &DiagnosticsController::settled, this, &LiveController::checkShutdown);
    diskTimer_.setInterval(3000);
    connect(&diskTimer_, &QTimer::timeout, this, &LiveController::refresh);
    connect(&model_, &LiveModel::refreshRequested, this, &LiveController::refresh);
    connect(&inspection_, &QFutureWatcher<Inspection>::finished, this, [this] {
        inspecting_ = false;
        const auto result = inspection_.result();
        diagnostics_.backend(result.capabilities);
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
    connect(&recorder, &video::Recorder::published, &model_, &LiveModel::recordingPublished);
    connect(&recorder, &video::Recorder::published, &library_, &LibraryController::publish);
    connect(&recorder, &video::Recorder::settled, this, &LiveController::refresh);
    connect(&model_, &LiveModel::startRequested, this, [this] {
        if (closing_ || library_.changingFiles() || !model_.running() || session_.recordingBusy() ||
            !writer_.value_or(false) || !model_.storageMessage().isEmpty() ||
            !model_.sourceMessage().isEmpty())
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
        } else if (model_.canRetry()) {
            auto input = source_;
            if (auto* file = std::get_if<video::Clip>(&input))
                file->offset = {};
            select(std::move(input), model_.library()->duration());
        }
    });
    connect(&model_, &LiveModel::networkRequested, this,
            [this](const QString& endpoint, int latency, int retries) {
                if (!model_.networkValid(endpoint) || latency < 0 || retries < 0)
                    return;
                select(video::Network{endpoint.toStdString(), static_cast<unsigned>(latency),
                                      static_cast<unsigned>(retries)});
            });
    connect(&model_, &LiveModel::disconnectRequested, this, [this] {
        if (!closing_ && std::holds_alternative<video::Network>(source_) &&
            !session_.recordingBusy())
            session_.stop();
    });
    connect(&model_, &LiveModel::patternRequested, this, [this] { select(video::TestPattern{}); });
    connect(&model_, &LiveModel::defaultRequested, this, [this] { select(options_.input); });
    connect(&library_, &LibraryController::openClip, this,
            [this](const video::Clip& clip, qint64 duration) {
                if (select(clip, duration))
                    emit model_.library()->playing();
                else
                    model_.library()->notify(
                        tr("Playback unavailable while the source is changing."), true);
            });
    connect(&library_, &LibraryController::settled, this, &LiveController::checkShutdown);
    connect(&library_, &LibraryController::volumeChanged, this, &LiveController::refresh);
    connect(&session_, &video::Session::positionChanged, this, [this](qint64 ms) {
        auto* browser = model_.library();
        if (browser->duration() > 0)
            browser->timeline(browser->duration(), ms);
    });
    connect(model_.library(), &LibraryModel::seekRequested, this, [this](qint64 position) {
        const auto duration = model_.library()->duration();
        const auto* selected = std::get_if<video::Clip>(&source_);
        if (!selected || session_.recordingBusy() || position < 0 || position >= duration)
            return;
        auto clip = *selected;
        clip.offset = std::chrono::milliseconds(position);
        select(std::move(clip), duration);
    });
    updateCapture();
}

bool LiveController::attach(QQuickWindow& window)
{
    auto* host = window.findChild<QQuickItem*>("pictureHost");
    if (!host || surface_)
        return false;
    auto* engine = qmlEngine(host);
    if (!engine)
        return false;
    library_.attach(*engine);
    auto* surface = new video::Surface(host);
    surface_ = surface;
    diagnostics_.attach(window, *surface);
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
            diagnostics_.submitted(session_.state().latest->arrival);
        }
    });
}

bool LiveController::select(video::Source source, qint64 duration)
{
    if (closing_ || session_.recordingBusy() || library_.changingFiles() || !video::valid(source))
        return false;
    if (session_.displayFailed())
        bind();
    if (session_.select(source)) {
        source_ = std::move(source);
        library_.viewing(source_);
        const auto* clip = std::get_if<video::Clip>(&source_);
        model_.library()->timeline(duration, clip ? clip->offset.count() : 0);
        present();
        return true;
    }
    return false;
}

void LiveController::present()
{
    const auto& state = session_.state();
    model_.present(source_, state, session_.displayFailed(),
                   state.latest && video::encodable(state.latest->format));
}

void LiveController::updateCapture()
{
    library_.recording(session_.recordingBusy());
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
                auto capabilities = writer ? video::Capabilities{} : backend->inspect();
                return Inspection{writer.value_or(capabilities.webmRecording),
                                  video::diskAvailable(options.directory, options.createFolder),
                                  std::move(capabilities)};
            } catch (...) {
                return Inspection{};
            }
        }));
}

void LiveController::shutdown()
{
    closing_ = true;
    diskTimer_.stop();
    diagnostics_.shutdown();
    library_.shutdown();
    session_.stop();
    checkShutdown();
}

void LiveController::checkShutdown()
{
    if (closing_ && !pending())
        emit settled();
}
} // namespace gcs
