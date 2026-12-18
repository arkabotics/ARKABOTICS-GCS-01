#pragma once
#include <QtCore/QObject>
#include <QtCore/QVariantList>
#include <QtQml/qqmlregistration.h>
#include <gcs/contracts/Events.h>

namespace gcs
{
class EventModel : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Owned by the application")
    Q_PROPERTY(bool enabled READ enabled NOTIFY changed FINAL)
    Q_PROPERTY(QString status READ status NOTIFY changed FINAL)
    Q_PROPERTY(int pages READ pages NOTIFY changed FINAL)
    Q_PROPERTY(int page READ page NOTIFY changed FINAL)
    Q_PROPERTY(QVariantList entries READ entries NOTIFY changed FINAL)
public:
    void append(const HistoricalEvent& entry);
    void restore(Events previous);
    void setStatus(QString message);
    void setEnabled(bool enabled);
    bool enabled() const
    {
        return enabled_;
    }
    QString status() const
    {
        return status_;
    }
    int page() const
    {
        return page_;
    }
    int pages() const;
    QVariantList entries() const;
    Q_INVOKABLE void filter(int severity, int minutes);
    Q_INVOKABLE void showPage(int page);
signals:
    void changed();
    void toggleRequested();

private:
    bool matches(const HistoricalEvent& event) const;
    Events events_;
    int severity_{}, page_{};
    bool enabled_{true};
    UtcTime since_{};
    QString status_;
};
} // namespace gcs
