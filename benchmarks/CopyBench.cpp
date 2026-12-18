#include <gcs/diagnostics/Measurements.h>
#include <gcs/media/RecordingPorts.h>

#include <QtCore/QJsonArray>
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>

#include <cstdio>
#include <ctime>

int main()
{
    using namespace gcs;
    QJsonArray results;
    for (const QSize size : {QSize(1280, 720), QSize(1920, 1080)}) {
        QImage input(size, QImage::Format_RGB32);
        input.fill(Qt::darkGray);
        auto live = std::make_shared<std::atomic_size_t>(0);
        diag::Window samples;
        const auto start = std::clock();
        for (int i = 0; i < 300; ++i) {
            const auto before = video::Clock::now();
            auto copy = std::make_unique<video::RecordingFrame>(input, live);
            const auto after = video::Clock::now();
            if (copy->pixels.isNull() || copy->pixels.constBits() == input.constBits() ||
                copy->occupancy != 1)
                return 1;
            samples.add(before, after);
        }
        const auto seconds = static_cast<double>(std::clock() - start) / CLOCKS_PER_SEC;
        const auto stats = samples.summarize(video::Clock::now());
        if (*live || stats.count != 300)
            return 1;
        results.append(QJsonObject{{"width", size.width()},
                                   {"height", size.height()},
                                   {"bytesPerCopy", qint64(input.sizeInBytes())},
                                   {"frames", 300},
                                   {"cpuSeconds", seconds},
                                   {"p50Ms", stats.p50},
                                   {"p95Ms", stats.p95},
                                   {"p99Ms", stats.p99}});
    }
    std::puts(QJsonDocument(results).toJson().constData());
}
