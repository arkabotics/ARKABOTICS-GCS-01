#include "MapSurface.h"
#include <QtGui/QOpenGLContext>
#include <QtGui/QOpenGLFunctions>
#include <QtOpenGL/QOpenGLFramebufferObject>
#include <QtQuick/QQuickOpenGLUtils>
#include <QtQuick/QQuickWindow>
#include <algorithm>
#include <cmath>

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
constexpr double earthCircumference = 40075016.686;
} // namespace
MapSurface::MapSurface(QQuickItem* host, MapStorage& storage, QMapLibre::Settings settings,
                       QString attribution, bool detailed)
    : QQuickFramebufferObject(host), storage_(storage), settings_(std::move(settings)),
      attribution_(std::move(attribution)), detailed_(detailed), state_(tr("Opening map…"))
{
    setMirrorVertically(true);
    setSize(host->size());
    const auto resize = [this, host] { setSize(host->size()); };
    connect(host, &QQuickItem::widthChanged, this, resize);
    connect(host, &QQuickItem::heightChanged, this, resize);
    deadline_.setSingleShot(true);
    deadline_.setInterval(12000);
    retry_.setSingleShot(true);
    connect(&deadline_, &QTimer::timeout, this, [this] { fail(tr("Map request timed out")); });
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
    storage_.prepare();
}
qreal MapSurface::pixelRatio() const
{
    return detailed_ && window() ? window()->effectiveDevicePixelRatio() : 1.;
}
QQuickFramebufferObject::Renderer* MapSurface::createRenderer() const
{
    auto* renderer = new MapRenderer;
    connect(renderer, &MapRenderer::unavailable, this, &MapSurface::framebufferFailed,
            Qt::QueuedConnection);
    return renderer;
}

void MapSurface::retire()
{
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
    failed_ = false;
    if (storage_.cachePath().isEmpty() || settings_.styles().front().url.isEmpty()) {
        retries_ = 2;
        fail(tr("Map configuration or cache unavailable"));
        return;
    }
    state_ = tr("Loading map resources…");
    emit stateChanged();
    settings_.setCacheDatabasePath(storage_.cachePath());
    map_ = {
        new QMapLibre::Map(nullptr, settings_, size().toSize().expandedTo({1, 1}), pixelRatio()),
        [](QMapLibre::Map* value) { value->deleteLater(); }};
    auto* current = map_.get();
    const auto camera = storage_.camera();
    current->setCoordinateZoom({camera.lat, camera.lon}, camera.zoom);
    current->setBearing(camera.bearing);
    connect(current, &QMapLibre::Map::needsRendering, this, &QQuickItem::update);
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
                if (change == QMapLibre::Map::MapChangeDidFinishLoadingStyle)
                    styleLoaded_ = true;
                if (change == QMapLibre::Map::MapChangeDidFinishRenderingFrameFullyRendered &&
                    styleLoaded_ && current->isFullyLoaded()) {
                    deadline_.stop();
                    if (!state_.isEmpty()) {
                        state_.clear();
                        emit stateChanged();
                    }
                } else if (change == QMapLibre::Map::MapChangeDidFinishRenderingFrame &&
                           !deadline_.isActive()) {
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
    if (retries_ < 2) {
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
        storage_.prepare();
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
    geoMarker_ = marker.canConvert<QPointF>() ? marker : QVariant{};
    geoPaths_ = paths;
    project();
}
void MapSurface::project()
{
    paths_.clear();
    if (map_) {
        const double centerLongitude = map_->longitude();
        const auto nearest = [](double value, double reference) {
            return reference + std::remainder(value - reference, 360.);
        };
        if (geoMarker_.isValid()) {
            const auto point = geoMarker_.toPointF();
            marker_ = map_->pixelForCoordinate({point.y(), nearest(point.x(), centerLongitude)});
        }
        for (const auto& segment : std::as_const(geoPaths_)) {
            QVariantList line;
            const auto points = segment.toList();
            line.reserve(points.size());
            double longitude = centerLongitude;
            for (const auto& value : points) {
                const auto point = value.toPointF();
                longitude = nearest(point.x(), longitude);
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
    project();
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
    }
}
void MapSurface::center()
{
    if (map_ && geoMarker_.isValid()) {
        const auto p = geoMarker_.toPointF();
        map_->setCoordinate({p.y(), p.x()});
        moved();
    }
}
QString MapSurface::scaleText() const
{
    if (!map_)
        return {};
    const auto meters = 80 * earthCircumference * std::cos(qDegreesToRadians(map_->latitude())) /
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
