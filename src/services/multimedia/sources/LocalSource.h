#pragma once

#include <gcs/domain/media/Video.h>

#include <QtCore/QFile>
#include <QtCore/QString>

namespace gcs::video
{
enum class Input : std::uint8_t { Pattern, Camera, WebM, Mp4 };
// Confined to the backend thread. Own the descriptor until the graph is retired.
class LocalSource final
{
public:
    [[nodiscard]] Error open(const Source& source);
    [[nodiscard]] bool unchanged() const;
    [[nodiscard]] Input input() const
    {
        return input_;
    }
    [[nodiscard]] int descriptor() const
    {
        return file_.handle();
    }
    [[nodiscard]] const QString& device() const
    {
        return device_;
    }

private:
    Input input_ = Input::Pattern;
    QFile file_;
    QString device_;
    qint64 length_{};
    qint64 modifiedSeconds_{};
    qint64 modifiedNs_{};
};
} // namespace gcs::video
