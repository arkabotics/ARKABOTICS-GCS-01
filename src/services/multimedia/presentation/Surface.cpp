#include <gcs/media/Surface.h>

#include <QtQuick/QQuickWindow>
#include <QtQuick/QSGSimpleTextureNode>
#include <QtQuick/QSGTexture>

#include <memory>

namespace gcs::video
{
namespace
{
class Picture final : public QSGSimpleTextureNode
{
public:
    // The scene graph owns the node. Destroy replaced textures on its render context.
    std::unique_ptr<QSGTexture> owned;
};
} // namespace

Surface::Surface(QQuickItem* parent) : QQuickItem(parent)
{
    setFlag(ItemHasContents);
}

void Surface::submit(QImage image, int aspectWidth, int aspectHeight)
{
    displaySize_ = {image.width() * (static_cast<double>(aspectWidth) / aspectHeight),
                    static_cast<double>(image.height())};
    latest_ = std::move(image);
    update();
}

void Surface::geometryChange(const QRectF& now, const QRectF& previous)
{
    QQuickItem::geometryChange(now, previous);
    if (now.size() != previous.size())
        update();
}

QSGNode* Surface::updatePaintNode(QSGNode* previous, UpdatePaintNodeData*)
{
    // Qt blocks GUI mutations during scene graph synchronization.
    auto* node = static_cast<Picture*>(previous);
    if (displaySize_.isEmpty()) {
        delete node;
        return nullptr;
    }
    if (!latest_.isNull()) {
        auto* texture = window()->createTextureFromImage(latest_, QQuickWindow::TextureIsOpaque);
        latest_ = {};
        if (!texture) {
            delete node;
            emit outputFailed();
            return nullptr;
        }
        if (!node)
            node = new Picture;
        node->setTexture(texture);
        node->owned.reset(texture);
        ++*textures_;
    }
    if (node) {
        const auto fit = displaySize_.scaled(boundingRect().size(), Qt::KeepAspectRatio);
        node->setRect((width() - fit.width()) / 2, (height() - fit.height()) / 2, fit.width(),
                      fit.height());
        node->setFiltering(QSGTexture::Linear);
    }
    return node;
}
} // namespace gcs::video
