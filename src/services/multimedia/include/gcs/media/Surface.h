#pragma once

#include <QtGui/QImage>
#include <QtQuick/QQuickItem>

#include <atomic>
#include <memory>

namespace gcs::video
{
// Single-window engineering endpoint. Never forwards images to a model or QML.
class Surface final : public QQuickItem
{
    Q_OBJECT
public:
    explicit Surface(QQuickItem* parent);
    void submit(QImage image, int aspectWidth = 1, int aspectHeight = 1);
    [[nodiscard]] quint64 textureCount() const
    {
        return textures_->load();
    }
    // A render callback may finish after the GUI disconnects the observer.
    [[nodiscard]] std::shared_ptr<const std::atomic<quint64>> textureCounter() const
    {
        return textures_;
    }
signals:
    void outputFailed();

protected:
    QSGNode* updatePaintNode(QSGNode* previous, UpdatePaintNodeData*) override;
    void geometryChange(const QRectF& now, const QRectF& previous) override;

private:
    QImage latest_;
    QSizeF displaySize_;
    std::shared_ptr<std::atomic<quint64>> textures_ = std::make_shared<std::atomic<quint64>>(0);
};
} // namespace gcs::video
