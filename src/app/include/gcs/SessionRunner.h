#pragma once

#include <gcs/application/Session.h>
#include <gcs/presentation/SessionModel.h>

#include <QtCore/QFutureWatcher>
#include <QtCore/QTimer>

#include <functional>
#include <memory>

namespace gcs
{

// All public methods run on the GUI thread. The source moves into exactly one
// worker job at a time. It must not own thread-affine resources across calls.
class SessionRunner final : public QObject
{
    Q_OBJECT
public:
    using SimulationFactory = std::function<std::unique_ptr<Source>()>;
    explicit SessionRunner(SimulationFactory makeSimulation = {});
    ~SessionRunner() override;

    [[nodiscard]] SessionModel& model()
    {
        return model_;
    }
    [[nodiscard]] const Snapshot& snapshot() const
    {
        return session_.snapshot();
    }
    [[nodiscard]] Error open(std::unique_ptr<Source> source, bool autoplay = false);
    [[nodiscard]] Error play();
    [[nodiscard]] Error pause();
    [[nodiscard]] Error seek(Milliseconds target);
    void stop();

private:
    struct Completion {
        Request request;
        std::unique_ptr<Source> source;
        Result<Observation> result;
        Timeline timeline{};
    };

    void pump();
    void finished();
    void update();
    Session session_;
    SessionModel model_;
    QTimer timer_;
    std::stop_source cancellation_;
    std::unique_ptr<Source> source_;
    QFutureWatcher<Completion> watcher_;
    bool autoplay_ = false;
};

} // namespace gcs
