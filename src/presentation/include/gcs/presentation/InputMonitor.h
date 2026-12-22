#pragma once
#include <QtCore/QPointer>
#include <QtCore/QTimer>
#include <QtGui/QInputDevice>
#include <QtGui/QWindow>
#include <QtQml/qqmlregistration.h>
#include <gcs/domain/Models.h>

namespace gcs
{
class InputMonitor : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QObject* target READ target WRITE setTarget NOTIFY targetChanged FINAL)
    Q_PROPERTY(QPointF point READ point NOTIFY changed FINAL)
    Q_PROPERTY(int buttons READ buttons NOTIFY changed FINAL)
    Q_PROPERTY(int contacts READ contacts NOTIFY changed FINAL)
    Q_PROPERTY(int keys READ keys NOTIFY changed FINAL)
    Q_PROPERTY(QPoint stick READ stick NOTIFY changed FINAL)
    Q_PROPERTY(QString activity READ activity NOTIFY changed FINAL)
public:
    InputMonitor();
    QObject* target() const
    {
        return target_;
    }
    void setTarget(QObject* target);
    QPointF point() const;
    int buttons() const;
    QPoint stick() const
    {
        return {int(right_) - int(left_), int(up_) - int(down_)};
    }
    int contacts() const
    {
        return contacts_;
    }
    int keys() const
    {
        return keys_;
    }
    QString activity() const
    {
        return activity_;
    }
signals:
    void targetChanged();
    void changed();

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void reset();
    void watch(const QInputDevice* device);
    QPointer<QWindow> target_;
    LocalInputState state_;
    int keys_{}, contacts_{};
    bool left_{}, right_{}, up_{}, down_{};
    QString activity_;
    QTimer motion_;
};
} // namespace gcs
