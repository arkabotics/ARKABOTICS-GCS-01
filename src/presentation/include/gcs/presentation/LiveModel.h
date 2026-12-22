#pragma once

#include <QtCore/QObject>
#include <QtQml/qqmlregistration.h>
#include <gcs/domain/media/Capture.h>
#include <gcs/presentation/DiagnosticsModel.h>
#include <gcs/presentation/LibraryModel.h>

namespace gcs
{
// GUI-owned projection. Commands are requests, never optimistic changes to state.
class LiveModel : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(LiveModel)
    QML_UNCREATABLE("The composition root owns the live model")
    Q_PROPERTY(bool network READ network NOTIFY sourceChanged FINAL)
    Q_PROPERTY(QString streamInfo READ streamInfo NOTIFY sourceChanged FINAL)
    Q_PROPERTY(double aspect READ aspect NOTIFY sourceChanged FINAL)
    Q_PROPERTY(bool displayLost READ displayLost NOTIFY sourceChanged FINAL)
    Q_PROPERTY(QString sourceLabel READ sourceLabel NOTIFY sourceChanged FINAL)
    Q_PROPERTY(QString resolution READ resolution NOTIFY sourceChanged FINAL)
    Q_PROPERTY(QString rate READ rate NOTIFY sourceChanged FINAL)
    Q_PROPERTY(QString sourceMessage READ sourceMessage NOTIFY sourceChanged FINAL)
    Q_PROPERTY(bool running READ running NOTIFY sourceChanged FINAL)
    Q_PROPERTY(bool canRetry READ canRetry NOTIFY sourceChanged FINAL)
    Q_PROPERTY(bool sourceFault READ sourceFault NOTIFY sourceChanged FINAL)
    Q_PROPERTY(QString timerText READ timerText NOTIFY recordingChanged FINAL)
    Q_PROPERTY(QString recordLabel READ recordLabel NOTIFY recordingChanged FINAL)
    Q_PROPERTY(QString recordNotice READ recordNotice NOTIFY recordingChanged FINAL)
    Q_PROPERTY(bool recordFailed READ recordFailed NOTIFY recordingChanged FINAL)
    Q_PROPERTY(bool busy READ busy NOTIFY recordingChanged FINAL)
    Q_PROPERTY(bool recording READ recording NOTIFY recordingChanged FINAL)
    Q_PROPERTY(bool canStop READ canStop NOTIFY recordingChanged FINAL)
    Q_PROPERTY(QString space READ space NOTIFY storageChanged FINAL)
    Q_PROPERTY(QString storageMessage READ storageMessage NOTIFY storageChanged FINAL)
    Q_PROPERTY(QString directory READ directory NOTIFY storageChanged FINAL)
    Q_PROPERTY(gcs::LibraryModel* library READ library CONSTANT FINAL)
    Q_PROPERTY(gcs::DiagnosticsModel* diagnostics READ diagnostics CONSTANT FINAL)
public:
    [[nodiscard]] bool network() const
    {
        return network_;
    }
    [[nodiscard]] QString streamInfo() const
    {
        return streamInfo_;
    }
    Q_INVOKABLE bool networkValid(const QString& endpoint) const;
    [[nodiscard]] DiagnosticsModel* diagnostics()
    {
        return &diagnostics_;
    }
    [[nodiscard]] double aspect() const
    {
        return aspect_;
    }
    [[nodiscard]] bool displayLost() const
    {
        return displayLost_;
    }
    [[nodiscard]] QString sourceLabel() const
    {
        return sourceLabel_;
    }
    [[nodiscard]] QString resolution() const
    {
        return resolution_;
    }
    [[nodiscard]] QString rate() const
    {
        return rate_;
    }
    [[nodiscard]] QString sourceMessage() const
    {
        return sourceMessage_;
    }
    [[nodiscard]] bool running() const
    {
        return running_;
    }
    [[nodiscard]] bool canRetry() const
    {
        return canRetry_;
    }
    [[nodiscard]] bool sourceFault() const
    {
        return sourceFault_;
    }
    [[nodiscard]] QString timerText() const
    {
        return timerText_;
    }
    [[nodiscard]] QString recordLabel() const
    {
        return recordLabel_;
    }
    [[nodiscard]] QString recordNotice() const
    {
        return recordNotice_;
    }
    [[nodiscard]] bool recordFailed() const
    {
        return recordFailed_;
    }
    [[nodiscard]] bool busy() const
    {
        return busy_;
    }
    [[nodiscard]] bool recording() const
    {
        return recording_;
    }
    [[nodiscard]] bool canStop() const
    {
        return canStop_;
    }
    [[nodiscard]] QString space() const
    {
        return space_;
    }
    [[nodiscard]] QString storageMessage() const
    {
        return storageMessage_;
    }
    [[nodiscard]] QString directory() const
    {
        return directory_;
    }
    [[nodiscard]] LibraryModel* library()
    {
        return &library_;
    }
    void present(const video::Source& source, const video::Snapshot& snapshot, bool displayFailed,
                 bool encodable);
    void capture(const video::CaptureState& state, bool busy);
    void storage(const QString& directory, qint64 bytes, bool writerAvailable, bool low);

signals:
    void startRequested();
    void stopRequested();
    void retryRequested();
    void defaultRequested();
    void networkRequested(const QString& endpoint, int latency, int retries);
    void disconnectRequested();
    void patternRequested();
    void refreshRequested();
    void sourceChanged();
    void recordingChanged();
    void recordingPublished();
    void storageChanged();

private:
    bool network_{};
    QString streamInfo_;
    double aspect_{1.0};
    bool displayLost_{};
    QString sourceLabel_{};
    QString resolution_{};
    QString rate_{};
    QString sourceMessage_{};
    bool running_{};
    bool canRetry_{};
    bool sourceFault_{};
    QString timerText_{};
    QString recordLabel_{};
    QString recordNotice_{};
    bool recordFailed_{};
    bool busy_{};
    bool recording_{};
    bool canStop_{};
    QString space_{};
    QString storageMessage_{};
    QString directory_{};
    LibraryModel library_;
    DiagnosticsModel diagnostics_;
};
} // namespace gcs
