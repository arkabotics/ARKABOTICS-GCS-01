#pragma once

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
    void shutdown();
    [[nodiscard]] bool pending() const
    {
        return session_.active() || inspecting_;
    }
    [[nodiscard]] const video::Snapshot& state() const
    {
        return session_.state();
    }

signals:
    void settled();

private:
    struct Inspection {
        bool writer{};
        qint64 bytes{-1};
    };
    void bind();
    void select(video::Source source);
    void refresh();
    void present();
    void updateCapture();
    void checkShutdown();

    const LiveOptions options_;
    video::Source source_;
    LiveModel model_;
    std::shared_ptr<const video::Backend> backend_;
    QThreadPool playback_;
    video::Session session_;
    QPointer<video::Surface> surface_;
    QFutureWatcher<Inspection> inspection_;
    QTimer diskTimer_;
    std::optional<bool> writer_;
    bool inspecting_{};
    bool closing_{};
};
} // namespace gcs
