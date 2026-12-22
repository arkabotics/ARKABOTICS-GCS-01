#include <QtGui/QKeyEvent>
#include <QtGui/QMouseEvent>
#include <QtGui/QTouchEvent>
#include <algorithm>
#include <bit>
#include <gcs/presentation/InputMonitor.h>
namespace gcs
{
using Clock = std::chrono::steady_clock;
InputMonitor::InputMonitor()
{
    motion_.setSingleShot(true);
    motion_.setInterval(50);
    connect(&motion_, &QTimer::timeout, this, &InputMonitor::changed);
}
void InputMonitor::setTarget(QObject* target)
{
    auto* window = qobject_cast<QWindow*>(target);
    if (target_ == window)
        return;
    if (target_)
        target_->removeEventFilter(this);
    target_ = window;
    reset();
    if (window)
        window->installEventFilter(this);
    emit targetChanged();
}
void InputMonitor::reset()
{
    motion_.stop();
    state_.clear(Clock::now());
    contacts_ = keys_ = 0;
    left_ = right_ = up_ = down_ = false;
    activity_ = tr("Waiting for local input");
    emit changed();
}
void InputMonitor::watch(const QInputDevice* device)
{
    if (device)
        connect(device, &QObject::destroyed, this, &InputMonitor::reset, Qt::UniqueConnection);
}
int InputMonitor::buttons() const
{
    return std::popcount(state_.heldButtons);
}
QPointF InputMonitor::point() const
{
    if (const auto& p = state_.pointer.value())
        return {p->xFraction, p->yFraction};
    return {-1, -1};
}

bool InputMonitor::eventFilter(QObject* watched, QEvent* event)
{
    if (!target_ || watched != target_)
        return false;
    const auto update = [this](QPointF pos) {
        state_.updatePointer(
            {pos.x() / std::max(1, target_->width()), pos.y() / std::max(1, target_->height())},
            Clock::now());
    };
    switch (event->type()) {
    case QEvent::WindowDeactivate:
    case QEvent::FocusOut:
    case QEvent::TouchCancel:
    case QEvent::Hide:
    case QEvent::UngrabMouse:
        reset();
        return false;
    case QEvent::KeyPress:
    case QEvent::KeyRelease: {
        const auto* key = static_cast<QKeyEvent*>(event);
        if (key->isAutoRepeat())
            return false;
        watch(key->device());
        const bool down = event->type() == QEvent::KeyPress;
        // A local two-axis test stick. Never consume events or forward commands.
        switch (key->key()) {
        case Qt::Key_Left:
            left_ = down;
            break;
        case Qt::Key_Right:
            right_ = down;
            break;
        case Qt::Key_Up:
            up_ = down;
            break;
        case Qt::Key_Down:
            down_ = down;
            break;
        default:
            break;
        }
        keys_ = std::clamp(keys_ + (down ? 1 : -1), 0, 256);
        activity_ = down ? tr("Key pressed") : tr("Key released");
        break;
    }
    case QEvent::MouseMove:
    case QEvent::MouseButtonDblClick:
    case QEvent::MouseButtonPress:
    case QEvent::MouseButtonRelease: {
        const auto* mouse = static_cast<QMouseEvent*>(event);
        if (mouse->source() != Qt::MouseEventNotSynthesized)
            return false;
        if (event->type() != QEvent::MouseMove)
            watch(mouse->device());
        update(mouse->position());
        state_.heldButtons = static_cast<std::uint32_t>(mouse->buttons().toInt());
        activity_ = buttons() ? tr("Pointer down") : tr("Pointer");
        break;
    }
    case QEvent::TouchBegin:
    case QEvent::TouchUpdate:
    case QEvent::TouchEnd: {
        const auto* touch = static_cast<QTouchEvent*>(event);
        if (event->type() == QEvent::TouchBegin)
            watch(touch->device());
        contacts_ = 0;
        for (const auto& point : touch->points()) {
            if (point.state() != QEventPoint::State::Released) {
                if (!contacts_)
                    update(point.position());
                ++contacts_;
            }
        }
        activity_ = contacts_ ? tr("Touch active") : tr("Touch released");
        break;
    }
    default:
        return false;
    }
    if (event->type() == QEvent::MouseMove || event->type() == QEvent::TouchUpdate) {
        if (!motion_.isActive())
            motion_.start();
    } else {
        motion_.stop();
        emit changed();
    }
    return false;
}
} // namespace gcs
