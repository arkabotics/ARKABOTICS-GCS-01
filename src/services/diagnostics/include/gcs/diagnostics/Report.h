#pragma once

#include <QtCore/QJsonArray>
#include <gcs/diagnostics/Platform.h>
#include <gcs/domain/media/Capture.h>

namespace gcs::diag
{
// One GUI-owned run. Keep frame counters local to a single session, even when
// a source changes several times between two manual samples.
class Report final
{
public:
    static constexpr int maxPoints = 60;
    static constexpr int maxEvents = 64;
    explicit Report(Time origin) : origin_(origin) {}
    void event(Time now, Count session, const QString& component, const QString& phase,
               const QString& error = {});
    void sample(Time now, const Resources& host, const video::Snapshot& source,
                const video::CaptureState& recording, const Window& processing,
                const RenderStats& render, bool visible, const QString& input);
    [[nodiscard]] QJsonObject document(const QJsonObject& environment) const;
    [[nodiscard]] const QJsonArray& samples() const
    {
        return samples_;
    }
    [[nodiscard]] const QJsonArray& events() const
    {
        return events_;
    }

private:
    struct Baseline {
        Time at;
        Resources host;
        Count session;
        Count received;
        Count videoSwaps;
        Count missed;
        bool visible;
    };
    Time origin_;
    std::optional<Baseline> previous_;
    QJsonArray samples_;
    QJsonArray events_;
    Count expiredEvents_{};
    Count expiredSamples_{};
};
} // namespace gcs::diag
