#include <QtCore/QCryptographicHash>
#include <QtCore/QDateTime>
#include <QtCore/QStandardPaths>
#include <algorithm>
#include <gcs/presentation/LibraryModel.h>

namespace gcs
{
namespace
{
QString clockText(qint64 ms)
{
    const auto seconds = ms / 1000;
    const auto hours = seconds / 3600;
    return (hours ? QString::number(hours) + ":" : QString{}) +
           QStringLiteral("%1:%2")
               .arg(seconds / 60 % 60, 2, 10, QChar('0'))
               .arg(seconds % 60, 2, 10, QChar('0'));
}
QString key(const library::Item& item)
{
    return QString::fromLatin1(
        QCryptographicHash::hash(QByteArray::fromStdString(item.name) + "\n" +
                                     QByteArray::fromStdString(item.identity),
                                 QCryptographicHash::Sha256)
            .toHex());
}
} // namespace

QString LibraryModel::space() const
{
    if (result_.freeBytes < 0 || result_.capacity <= 0)
        return tr("Storage unavailable");
    return tr("%1 free of %2")
        .arg(QLocale().formattedDataSize(result_.freeBytes, 1),
             QLocale().formattedDataSize(result_.capacity, 1));
}

double LibraryModel::used() const
{
    if (result_.capacity <= 0 || result_.freeBytes < 0)
        return -1;
    return std::clamp(1.0 - static_cast<double>(result_.freeBytes) /
                                static_cast<double>(result_.capacity),
                      0.0, 1.0);
}

QString LibraryModel::exportFolder() const
{
    return QStandardPaths::writableLocation(QStandardPaths::DownloadLocation);
}

void LibraryModel::show(library::Page page)
{
    result_ = std::move(page);
    rows_.clear();
    for (const auto& item : result_.items) {
        const auto format = item.width > 0 ? tr("%1 × %2  ·  %3")
                                                 .arg(item.width)
                                                 .arg(item.height)
                                                 .arg(QString::fromStdString(item.codec))
                                           : tr("Format unknown");
        const auto date =
            item.utcMs > 0
                ? QDateTime::fromMSecsSinceEpoch(item.utcMs).toString("dd MMM yyyy  ·  HH:mm:ss")
                : tr("Date unknown");
        rows_.append(QVariantMap{
            {"key", key(item)},
            {"name", QString::fromStdString(item.name)},
            {"date", date},
            {"format", format},
            {"size", item.bytes > 0 ? QLocale().formattedDataSize(item.bytes, 1) : tr("Unknown")},
            {"duration", item.durationMs > 0 ? clockText(item.durationMs) : QStringLiteral("—")},
            {"owned", item.owned},
            {"issue", QString::fromStdString(item.issue)},
            {"poster", item.poster.empty()
                           ? QString{}
                           : "image://posters/" + QString::fromStdString(item.poster)}});
    }
    emit pageChanged();
}

std::optional<library::Item> LibraryModel::find(const QString& token) const
{
    for (const auto& item : result_.items)
        if (key(item) == token && item.issue.empty())
            return item;
    return {};
}

void LibraryModel::recovery(int count, const QString& error)
{
    recoveryWarning_ = !error.isEmpty() ? tr("Recording review failed. Refresh the library.")
                       : count
                           ? tr("%1 recording file(s) need review. Originals retained.").arg(count)
                           : QString{};
    notify(error.isEmpty() ? indexWarning() : error, !error.isEmpty());
}

void LibraryModel::publication(const QString& error)
{
    if (error.isEmpty()) {
        ++publications_;
        emit published();
    }
    indexWarning_ = error.isEmpty() ? QString{} : tr("File saved. Library indexing failed.");
    notify(error.isEmpty() ? QString{} : indexWarning_ + " " + error, !error.isEmpty());
}

void LibraryModel::progress(bool busy)
{
    if (busy_ == busy)
        return;
    busy_ = busy;
    emit progressChanged();
}
void LibraryModel::notify(QString message, bool failed)
{
    notice_ = std::move(message);
    failed_ = failed;
    emit noticeChanged();
}
void LibraryModel::timeline(qint64 duration, qint64 position)
{
    if (duration_ == duration && position_ == position)
        return;
    duration_ = duration;
    position_ = std::clamp<qint64>(position, 0, duration_);
    emit timingChanged();
}
QString LibraryModel::elapsed() const
{
    return clockText(position_) + " / " + clockText(duration_);
}
} // namespace gcs
