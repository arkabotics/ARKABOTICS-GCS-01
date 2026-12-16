#pragma once

#include <QtGui/QImage>
#include <QtQuick/QQuickItem>

#include <atomic>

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
        return textures_.load();
    }
signals:
    void outputFailed();

protected:
    QSGNode* updatePaintNode(QSGNode* previous, UpdatePaintNodeData*) override;
    void geometryChange(const QRectF& now, const QRectF& previous) override;

private:
    QImage latest_;
    QSizeF displaySize_;
    std::atomic<quint64> textures_{};
};
} // namespace gcs::video
