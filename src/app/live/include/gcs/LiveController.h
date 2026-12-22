#pragma once

#include <gcs/DiagnosticsController.h>
#include <gcs/LibraryController.h>
#include <gcs/media/Session.h>
#include <gcs/media/Surface.h>
#include <gcs/presentation/LiveModel.h>

#include <QtCore/QPointer>

class QCommandLineParser;
class QQuickWindow;
namespace gcs
{
struct LiveOptions {
    video::Source input{video::TestPattern{}};
    QString directory;
    bool createFolder{};
    QString catalogData{};
};
void addVideoOptions(QCommandLineParser& parser);
[[nodiscard]] std::optional<LiveOptions> videoOptions(const QCommandLineParser& parser);

// Composition adapter. The window owns the endpoint. Only this owner starts
// or retires media. Keep it alive until the session and storage job settle.
class LiveController final : public QObject
{
    Q_OBJECT
public:
    explicit LiveController(LiveOptions options);
    [[nodiscard]] LiveModel& model()
    {
        return model_;
    }
    [[nodiscard]] bool attach(QQuickWindow& window);
    void configure(Sampling sampling)
    {
        diagnostics_.configure(sampling);
    }
    void shutdown();
    [[nodiscard]] bool pending() const
    {
        return session_.active() || inspecting_ || library_.pending() || diagnostics_.pending();
    }
    [[nodiscard]] const video::Snapshot& state() const
    {
        return session_.state();
    }
    [[nodiscard]] const video::CaptureState& recordingState() const
    {
        return session_.recordingState();
    }
    // Startup evidence for the initial source, before any navigation or replacement.
    [[nodiscard]] bool hasVideoTexture() const
    {
        return surface_ && surface_->textureCount() != 0;
    }

signals:
    void settled();

private:
    struct Inspection {
        bool writer{};
        qint64 bytes{-1};
        video::Capabilities capabilities{};
    };
    void bind();
    bool select(video::Source source, qint64 duration = 0);
    void refresh();
    void present();
    void updateCapture();
    void checkShutdown();

    const LiveOptions options_;
    video::Source source_;
    LiveModel model_;
    std::shared_ptr<const video::Backend> backend_;
    LibraryController library_;
    QThreadPool playback_;
    video::Session session_;
    DiagnosticsController diagnostics_;
    QPointer<video::Surface> surface_;
    QFutureWatcher<Inspection> inspection_;
    QTimer diskTimer_;
    std::optional<bool> writer_;
    bool inspecting_{};
    bool closing_{};
};
} // namespace gcs
