#pragma once

#include <QtCore/QJsonArray>
#include <QtCore/QJsonObject>
#include <QtCore/QObject>
#include <QtCore/QVariant>
#include <QtQml/qqmlregistration.h>

namespace gcs
{
// Sampled projections only. The controller owns collection and report I/O.
class DiagnosticsModel : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(DiagnosticsModel)
    QML_UNCREATABLE("Owned by LiveModel")
    Q_PROPERTY(bool active READ active NOTIFY statusChanged FINAL)
    Q_PROPERTY(int interval READ interval NOTIFY statusChanged FINAL)
    Q_PROPERTY(bool collecting READ collecting NOTIFY statusChanged FINAL)
    Q_PROPERTY(bool exporting READ exporting NOTIFY exportChanged FINAL)
    Q_PROPERTY(QString path READ path NOTIFY exportChanged FINAL)
    Q_PROPERTY(QString error READ error NOTIFY exportChanged FINAL)
    Q_PROPERTY(QVariantMap reading READ reading NOTIFY updated FINAL)
    Q_PROPERTY(QVariantList events READ events NOTIFY eventsChanged FINAL)
public:
    [[nodiscard]] bool active() const
    {
        return active_;
    }
    [[nodiscard]] bool collecting() const
    {
        return collecting_;
    }
    [[nodiscard]] int interval() const
    {
        return interval_;
    }
    [[nodiscard]] bool exporting() const
    {
        return exporting_;
    }
    [[nodiscard]] QString path() const
    {
        return path_;
    }
    [[nodiscard]] QString error() const
    {
        return error_;
    }
    [[nodiscard]] QVariantMap reading() const
    {
        return reading_;
    }
    [[nodiscard]] QVariantList events() const
    {
        return events_;
    }
    void status(bool active, int interval, bool collecting);
    void publish(const QJsonArray& samples, const QJsonObject& environment);
    void log(const QJsonArray& entries);
    void saved(bool exporting, const QString& path = {}, const QString& error = {});
signals:
    void toggleRequested();
    void sampleRequested();
    void exportRequested();
    void updated();
    void eventsChanged();
    void statusChanged();
    void exportChanged();

private:
    bool active_{};
    int interval_{};
    bool collecting_{};
    bool exporting_{};
    QString path_;
    QString error_;
    QVariantMap reading_;
    QVariantList events_;
};
} // namespace gcs
