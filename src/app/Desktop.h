#pragma once
#include <QtCore/QSize>
#include <optional>

class QCommandLineParser;
class QQuickWindow;

namespace gcs
{
struct Desktop {
    bool enabled{};
    QSize preview;
    static std::optional<Desktop> parse(const QCommandLineParser& parser);
    void configure(QQuickWindow& window) const;
};
} // namespace gcs
