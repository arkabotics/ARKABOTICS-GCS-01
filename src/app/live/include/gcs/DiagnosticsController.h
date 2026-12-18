#pragma once

#include <QtCore/QPointer>
#include <gcs/diagnostics/Report.h>
#include <gcs/domain/Performance.h>
#include <gcs/media/Session.h>
#include <gcs/media/Surface.h>
#include <gcs/presentation/LiveModel.h>

namespace gcs
{
// GUI owner. Only the two direct scene graph callbacks share the render sampler.
class DiagnosticsController final : public QObject
{
    Q_OBJECT
public:
    DiagnosticsController(LiveModel& live, video::Session& session, QString directory,
                          bool createFolder, QString data);
    void attach(QQuickWindow& window, video::Surface& surface);
    void configure(Sampling sampling);
    void backend(const video::Capabilities& capabilities);
    void submitted(video::Clock::time_point arrival);
    void shutdown();
    [[nodiscard]] bool pending() const
    {
        return probing_ || exporting_;
    }

signals:
    void settled();

private:
    bool eventFilter(QObject*, QEvent* event) override;
    void start();
    void stop();
    void connectRender();
    void sourceChanged();
    void recordingChanged();
    void sample();
    void finish();
    void save();
    void update();

    LiveModel& live_;
    DiagnosticsModel& model_;
    video::Session& session_;
    const QString directory_;
    const bool createFolder_;
    QString reports_;
    QPointer<QQuickWindow> window_;
    QPointer<video::Surface> surface_;
    QMetaObject::Connection sync_, swap_;
    QTimer timer_;
    int interval_{5000};
    bool closing_{};
    bool probing_{};
    bool exporting_{};
    QFutureWatcher<diag::Resources> probe_;
    QFutureWatcher<diag::Export> export_;
    QJsonObject environment_;
    std::unique_ptr<diag::Report> report_;
    std::shared_ptr<diag::RenderSampler> render_;
    std::unique_ptr<diag::Window> processing_;
    diag::Count sessionId_{};
    QString lastSource_;
    QString lastCapture_;
};
} // namespace gcs
