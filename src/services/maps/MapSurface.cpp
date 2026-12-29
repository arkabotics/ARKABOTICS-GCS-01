#include "MapSurface.h"
#include <QMapLibre/Utils>
#include <QtGui/QOpenGLContext>
#include <QtGui/QOpenGLFunctions>
#include <QtNetwork/QNetworkInformation>
#include <QtOpenGL/QOpenGLFramebufferObject>
#include <QtQuick/QQuickOpenGLUtils>
#include <QtQuick/QQuickWindow>
#include <algorithm>
#include <cmath>
#include <gcs/domain/GeoMath.h>

namespace gcs
{
namespace
{
// Qt calls these methods on the scene-graph thread with its GL context current.
// The render lease outlives a disappearing item. The map QObject retires on its owner thread.
class MapRenderer final : public QObject, public QQuickFramebufferObject::Renderer
{
    Q_OBJECT
public:
    ~MapRenderer() override
    {
        release();
    }
    void synchronize(QQuickFramebufferObject* item) override
    {
        auto* surface = static_cast<MapSurface*>(item);
        if (map_ != surface->map()) {
            release();
            map_ = surface->map();
            attempt_ = surface->attempts();
            reported_ = false;
        }
        const auto size = surface->size().toSize() * surface->pixelRatio();
        if (size != size_) {
            size_ = size;
            invalidateFramebufferObject();
        }
    }
    QOpenGLFramebufferObject* createFramebufferObject(const QSize&) override
    {
        return new QOpenGLFramebufferObject(size_.expandedTo({1, 1}),
                                            QOpenGLFramebufferObject::CombinedDepthStencil);
    }
    void render() override
    {
        auto* gl = QOpenGLContext::currentContext()->functions();
        QQuickOpenGLUtils::resetOpenGLState();
        auto* target = framebufferObject();
        if (!target || !target->isValid() || !target->handle()) {
            if (map_ && !reported_) {
                reported_ = true;
                emit unavailable(attempt_);
            }
            return;
        }
        gl->glViewport(0, 0, target->width(), target->height());
        GLint unpack = 4;
        gl->glGetIntegerv(GL_UNPACK_ALIGNMENT, &unpack);
        gl->glClearColor(0, 0, 0, 0);
        gl->glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
        if (map_) {
            map_->setOpenGLFramebufferObject(target->handle(), target->size());
            map_->render();
        }
        gl->glPixelStorei(GL_UNPACK_ALIGNMENT, unpack);
        QQuickOpenGLUtils::resetOpenGLState();
    }

signals:
    void unavailable(int attempt);

private:
    int attempt_{};
    bool reported_{};
    void release()
    {
        if (map_)
            map_->destroyRenderer();
        map_.reset();
    }
    QSize size_;
    std::shared_ptr<QMapLibre::Map> map_;
};
} // namespace
MapSurface::MapSurface(QQuickItem* host, MapStorage& storage, QMapLibre::Settings settings,
                       QString attribution, int profile, bool detailed)
    : QQuickFramebufferObject(host), storage_(storage), settings_(std::move(settings)),
      attribution_(std::move(attribution)), budget_(maps::budget(profile)), detailed_(detailed),
      state_(tr("Opening map…"))
{
    if (QNetworkInformation::loadDefaultBackend()) {
        auto* info = QNetworkInformation::instance();
        const auto local = QUrl(settings_.styles().front().url).host();
        if (local != "localhost" && local != "127.0.0.1" && local != "::1") {
            using Reach = QNetworkInformation::Reachability;
            disconnected_ = info->reachability() == Reach::Disconnected;
            connect(info, &QNetworkInformation::reachabilityChanged, this, [this](Reach reach) {
                const bool before = cacheOnly();
                disconnected_ = reach == Reach::Disconnected;
                if (before != cacheOnly())
                    refreshNetwork();
            });
        }
    }
    connect(&storage_, &MapStorage::unsafeCache, this, [this] {
        retries_ = 2;
        fail(tr("Cache missing, unsafe or low disk space"));
    });
    setMirrorVertically(true);
    setSize(host->size());
    const auto resize = [this, host] { setSize(host->size()); };
    connect(host, &QQuickItem::widthChanged, this, resize);
    connect(host, &QQuickItem::heightChanged, this, resize);
    frame_.setSingleShot(true);
    frame_.setTimerType(Qt::PreciseTimer);
    connect(&frame_, &QTimer::timeout, this, [this] {
        if (map_ && isVisible()) {
            if (cameraDirty_) {
                cameraDirty_ = false;
                project();
            }
            ++renderUpdates_;
            update();
        }
    });
    deadline_.setSingleShot(true);
    deadline_.setInterval(12000);
    retry_.setSingleShot(true);
    connect(&deadline_, &QTimer::timeout, this, [this] {
        if (cacheOnly() && styleLoaded_) {
            state_ = tr("Missing cached resources");
            emit stateChanged();
            return;
        }
        fail(cacheOnly() ? tr("No cached style") : tr("Map request timed out"));
    });
    connect(&retry_, &QTimer::timeout, this, &MapSurface::start);
    connect(&storage_, &MapStorage::storageChanged, this, &MapSurface::stateChanged);
    connect(&storage_, &MapStorage::prepared, this, &MapSurface::start);
    connect(
        window(), &QQuickWindow::sceneGraphInvalidated, this,
        [this] {
            retry_.stop();
            retire();
        },
        Qt::QueuedConnection);
    connect(
        window(), &QQuickWindow::sceneGraphInitialized, this,
        [this] {
            if (storage_.ready() && !map_ && !failed_)
                start();
        },
        Qt::QueuedConnection);
    storage_.prepare(budget_.cacheMiB == 16);
}
MapSurface::~MapSurface()
{
    storage_.monitor(false);
    if (probe_)
        disconnect(probe_, nullptr, this, nullptr);
}

void MapSurface::setCacheOnly(bool enabled)
{
    storage_.requestOffline(enabled);
    refreshNetwork();
}

void MapSurface::refreshNetwork()
{
    retry_.stop();
    retries_ = 0;
    if (cacheOnly())
        QMapLibre::setNetworkMode(QMapLibre::Offline);
    retire();
    state_ = tr("Opening map…");
    failed_ = false;
    emit stateChanged();
    storage_.prepare(budget_.cacheMiB == 16);
}

// A completed frame can be cached. Verify the style endpoint separately, once per
// online attempt. No resource bodies, redirects, background polling or tile probes.
void MapSurface::checkEndpoint()
{
    if (cacheOnly() || checked_)
        return;
    checked_ = true;
    QNetworkRequest request(QUrl(settings_.styles().front().url));
    request.setRawHeader("User-Agent",
                         (settings_.clientName() + "/" + settings_.clientVersion()).toUtf8());
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         QNetworkRequest::ManualRedirectPolicy);
    request.setTransferTimeout(4000);
    probe_ = network_.head(request);
    connect(probe_, &QNetworkReply::finished, this, [this] {
        const auto code = probe_->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        reachable_ = probe_->error() == QNetworkReply::NoError && code >= 200 && code < 300;
        probe_->deleteLater();
        probe_ = nullptr;
        emit stateChanged();
    });
}

maps::Availability MapSurface::availabilityState() const
{
    using maps::Availability;
    if (!map_ || failed_ || !styleLoaded_)
        return Availability::Unavailable;
    if (!rendered_ || !state_.isEmpty())
        return Availability::Partial;
    if (cacheOnly())
        return Availability::Cached;
    return reachable_ ? Availability::Online : Availability::Partial;
}

QString MapSurface::availability() const
{
    using maps::Availability;
    switch (availabilityState()) {
    case Availability::Online:
        return tr("ONLINE");
    case Availability::Cached:
        return tr("CACHED");
    case Availability::OfflineCoverageAvailable:
        return tr("OFFLINE COVERAGE AVAILABLE");
    case Availability::Partial:
        return tr("PARTIAL COVERAGE");
    case Availability::Unavailable:
        return tr("MAP UNAVAILABLE");
    }
    Q_UNREACHABLE();
}

QString MapSurface::cacheInfo() const
{
    const auto& cache = storage_.cache();
    if (cache.recovered)
        return tr("Cache rebuilt");
    return cache.modified.isEmpty() ? tr("No region download")
                                    : tr("Tile modified %1 UTC").arg(cache.modified);
}

qreal MapSurface::pixelRatio() const
{
    const auto desired = detailed_ && window() ? window()->effectiveDevicePixelRatio() : 1.;
    return std::min(desired, budget_.maximumPixelRatio);
}
QQuickFramebufferObject::Renderer* MapSurface::createRenderer() const
{
    auto* renderer = new MapRenderer;
    connect(renderer, &MapRenderer::unavailable, this, &MapSurface::framebufferFailed,
            Qt::QueuedConnection);
    return renderer;
}

void MapSurface::requestFrame()
{
    ++renderRequests_;
    if (!frame_.isActive() && isVisible())
        frame_.start(budget_.frameMs);
}

QVariantMap MapSurface::diagnostics() const
{
    return {{QStringLiteral("loadMs"), loadMs_},
            {QStringLiteral("nativeRenderRequests"), renderRequests_},
            {QStringLiteral("scheduledNativeUpdates"), renderUpdates_},
            {QStringLiteral("markerProjections"), markerProjects_},
            {QStringLiteral("trailProjections"), trailProjects_},
            {QStringLiteral("pixelRatio"), pixelRatio()},
            {QStringLiteral("frameIntervalMs"), budget_.frameMs},
            {QStringLiteral("cacheMiB"), budget_.cacheMiB}};
}

void MapSurface::retire()
{
    frame_.stop();
    cameraDirty_ = false;
    storage_.monitor(false);
    if (probe_) {
        disconnect(probe_, nullptr, this, nullptr);
        probe_->abort();
        probe_->deleteLater();
        probe_ = nullptr;
    }
    rendered_ = reachable_ = checked_ = false;
    if (map_)
        disconnect(map_.get(), nullptr, this, nullptr);
    map_.reset();
    deadline_.stop();
    styleLoaded_ = false;
    update();
    project();
}
void MapSurface::start()
{
    retire();
    ++attempts_;
    opening_.start();
    loadMs_ = -1;
    failed_ = false;
    if (storage_.cachePath().isEmpty() || settings_.styles().front().url.isEmpty()) {
        retries_ = 2;
        fail(tr("Map configuration or cache unavailable"));
        return;
    }
    state_ = tr("Loading map resources…");
    emit stateChanged();
    QMapLibre::setNetworkMode(cacheOnly() ? QMapLibre::Offline : QMapLibre::Online);
    deadline_.setInterval(cacheOnly() ? 3500 : 12000);
    settings_.setCacheDatabaseMaximumSize(budget_.cacheMiB * 1024U * 1024U);
    settings_.setCacheDatabasePath(storage_.cachePath());
    storage_.monitor(true);
    map_ = {
        new QMapLibre::Map(nullptr, settings_, size().toSize().expandedTo({1, 1}), pixelRatio()),
        [](QMapLibre::Map* value) { value->deleteLater(); }};
    auto* current = map_.get();
    const auto camera = storage_.camera();
    current->setCoordinateZoom({camera.lat, camera.lon}, camera.zoom);
    current->setBearing(camera.bearing);
    connect(current, &QMapLibre::Map::needsRendering, this, &MapSurface::requestFrame);
    connect(
        current, &QMapLibre::Map::mapLoadingFailed, this,
        [this, attempt = attempts_] {
            if (attempt == attempts_ && map_)
                fail(tr("Map resource failed"));
        },
        Qt::QueuedConnection);
    connect(current, &QMapLibre::Map::mapChanged, this,
            [this, current](QMapLibre::Map::MapChange change) {
                if (current != map_.get())
                    return;
                if (change == QMapLibre::Map::MapChangeDidFinishLoadingStyle) {
                    styleLoaded_ = true;
                    emit stateChanged();
                }
                if (change == QMapLibre::Map::MapChangeDidFinishRenderingFrameFullyRendered &&
                    styleLoaded_ && current->isFullyLoaded()) {
                    deadline_.stop();
                    if (loadMs_ < 0)
                        loadMs_ = opening_.elapsed();
                    rendered_ = true;
                    checkEndpoint();
                    if (!state_.isEmpty()) {
                        state_.clear();
                        emit stateChanged();
                    }
                } else if (change == QMapLibre::Map::MapChangeDidFinishRenderingFrame &&
                           !deadline_.isActive() && state_.isEmpty()) {
                    state_ = tr("Loading map resources…");
                    deadline_.start();
                    emit stateChanged();
                }
            });
    deadline_.start();
    current->setStyleUrl(settings_.styles().front().url);
    project();
    update();
}
void MapSurface::framebufferFailed(int attempt)
{
    if (map_ && attempt == attempts_)
        fail(tr("Map framebuffer unavailable"));
}

void MapSurface::fail(const QString& reason)
{
    retire();
    failed_ = true;
    state_ = reason;
    if (!cacheOnly() && retries_ < 2) {
        retry_.start(1000 << retries_++);
        state_ += tr(" · Retrying…");
    }
    emit stateChanged();
}
void MapSurface::retry()
{
    if (canRetry()) {
        retries_ = 0;
        failed_ = false;
        state_ = tr("Opening map…");
        emit stateChanged();
        storage_.prepare(budget_.cacheMiB == 16);
    }
}
QString MapSurface::status() const
{
    return storage_.writable() ? state_ : state_ + tr(" · Viewport storage unavailable");
}
void MapSurface::geometryChange(const QRectF& current, const QRectF& previous)
{
    QQuickFramebufferObject::geometryChange(current, previous);
    if (map_ && current.size() != previous.size()) {
        map_->resize(current.size().toSize().expandedTo({1, 1}));
        project();
    }
}
void MapSurface::itemChange(ItemChange change, const ItemChangeData& data)
{
    QQuickFramebufferObject::itemChange(change, data);
    if (change == ItemDevicePixelRatioHasChanged && map_)
        start();
}
void MapSurface::track(const QVariant& marker, const QVariantList& paths)
{
    const auto next = marker.canConvert<QPointF>() ? marker : QVariant{};
    const bool changed = geoPaths_ != paths;
    if (next == geoMarker_ && !changed)
        return;
    geoMarker_ = next;
    if (changed)
        geoPaths_ = paths;
    project(changed);
}
void MapSurface::project(bool geometry)
{
    if (geometry)
        paths_.clear();
    if (map_) {
        const double centerLongitude = map_->longitude();
        if (geoMarker_.isValid()) {
            const auto point = geoMarker_.toPointF();
            ++markerProjects_;
            marker_ = map_->pixelForCoordinate(
                {point.y(), geo::nearestLongitude(point.x(), centerLongitude)});
        }
        if (!geometry) {
            emit projected();
            return;
        }
        ++trailProjects_;
        for (const auto& segment : std::as_const(geoPaths_)) {
            QVariantList line;
            const auto points = segment.toList();
            line.reserve(points.size());
            double longitude = centerLongitude;
            for (const auto& value : points) {
                const auto point = value.toPointF();
                longitude = geo::nearestLongitude(point.x(), longitude);
                line.append(map_->pixelForCoordinate({point.y(), longitude}));
            }
            paths_.append(QVariant(line));
        }
    }
    emit projected();
}
void MapSurface::moved()
{
    storage_.remember(
        {std::remainder(map_->longitude(), 360.), map_->latitude(), map_->zoom(), map_->bearing()});
    cameraDirty_ = true;
    requestFrame();
}
void MapSurface::gesture(QPointF delta, double factor, double angle, QPointF anchor)
{
    if (!map_)
        return;
    if (!delta.isNull())
        map_->moveBy(delta);
    if (std::isfinite(factor) && factor > 0 && factor != 1) {
        const auto zoom = map_->zoom();
        const auto limited = std::clamp(zoom + std::log2(factor), map_->minimumZoom(),
                                        std::min(22., map_->maximumZoom()));
        map_->scaleBy(std::exp2(limited - zoom), anchor);
    }
    if (std::isfinite(angle) && angle != 0)
        map_->setBearing(map_->bearing() - angle, anchor);
    moved();
}
void MapSurface::north()
{
    if (map_) {
        map_->setBearing(0);
        moved();
        cameraDirty_ = false;
        project();
    }
}
void MapSurface::center()
{
    if (map_ && geoMarker_.isValid()) {
        const auto p = geoMarker_.toPointF();
        map_->setCoordinate({p.y(), p.x()});
        moved();
        cameraDirty_ = false;
        project();
    }
}
QString MapSurface::scaleText() const
{
    if (!map_)
        return {};
    const auto meters = 80 * geo::earthCircumferenceM *
                        std::cos(qDegreesToRadians(map_->latitude())) /
                        (512 * std::exp2(map_->zoom()));
    return meters < 1000 ? tr("%1 m").arg(qRound(meters))
                         : tr("%1 km").arg(meters / 1000, 0, 'g', 2);
}
QString MapSurface::centerText() const
{
    return map_ ? tr("%1°, %2°")
                      .arg(map_->latitude(), 0, 'f', 5)
                      .arg(std::remainder(map_->longitude(), 360.), 0, 'f', 5)
                : QString{};
}
} // namespace gcs

#include "MapSurface.moc"
