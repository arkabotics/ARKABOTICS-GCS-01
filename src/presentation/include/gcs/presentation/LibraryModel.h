#pragma once
#include <QtCore/QVariantList>
#include <QtQml/qqmlregistration.h>
#include <gcs/contracts/Library.h>

namespace gcs
{
// GUI projection of one page. Action tokens bind the dialog to one exact revision.
class LibraryModel : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(LibraryModel)
    QML_UNCREATABLE("Owned by the application")
    Q_PROPERTY(QVariantList items READ items NOTIFY pageChanged FINAL)
    Q_PROPERTY(int page READ page NOTIFY pageChanged FINAL)
    Q_PROPERTY(int pages READ pages NOTIFY pageChanged FINAL)
    Q_PROPERTY(int total READ total NOTIFY pageChanged FINAL)
    Q_PROPERTY(QString space READ space NOTIFY pageChanged FINAL)
    Q_PROPERTY(double used READ used NOTIFY pageChanged FINAL)
    Q_PROPERTY(bool busy READ busy NOTIFY progressChanged FINAL)
    Q_PROPERTY(bool failed READ failed NOTIFY noticeChanged FINAL)
    Q_PROPERTY(QString indexWarning READ indexWarning NOTIFY noticeChanged FINAL)
    Q_PROPERTY(QString message READ message NOTIFY noticeChanged FINAL)
    Q_PROPERTY(QString exportFolder READ exportFolder CONSTANT FINAL)
    Q_PROPERTY(qint64 duration READ duration NOTIFY timingChanged FINAL)
    Q_PROPERTY(qint64 position READ position NOTIFY timingChanged FINAL)
    Q_PROPERTY(QString elapsed READ elapsed NOTIFY timingChanged FINAL)
public:
    [[nodiscard]] QVariantList items() const
    {
        return rows_;
    }
    [[nodiscard]] int page() const
    {
        return result_.index;
    }
    [[nodiscard]] int pages() const
    {
        return (total() + library::pageSize - 1) / library::pageSize;
    }
    [[nodiscard]] int total() const
    {
        return result_.total;
    }
    [[nodiscard]] QString space() const;
    [[nodiscard]] double used() const;
    [[nodiscard]] bool busy() const
    {
        return busy_;
    }
    [[nodiscard]] bool failed() const
    {
        return failed_;
    }
    [[nodiscard]] QString message() const
    {
        return notice_;
    }
    [[nodiscard]] QString exportFolder() const;
    [[nodiscard]] int publications() const
    {
        return publications_;
    }
    [[nodiscard]] qint64 duration() const
    {
        return duration_;
    }
    [[nodiscard]] qint64 position() const
    {
        return position_;
    }
    [[nodiscard]] QString elapsed() const;
    [[nodiscard]] std::optional<library::Item> find(const QString& token) const;
    void show(library::Page page);
    void progress(bool busy);
    void notify(QString message, bool failed = false);
    void publication(const QString& error);
    void recovery(int count, const QString& error);
    [[nodiscard]] QString indexWarning() const
    {
        return indexWarning_.isEmpty() ? recoveryWarning_ : indexWarning_;
    }
    void timeline(qint64 duration, qint64 position);
signals:
    void published();
    void browseRequested(QString search, int order, int page, bool refresh, bool release);
    void hidden();
    void playRequested(QString key);
    void exportRequested(QString key, QString folder);
    void deleteConfirmed(QString key);
    void seekRequested(qint64 position);
    void playing();
    void pageChanged();
    void progressChanged();
    void noticeChanged();
    void timingChanged();

private:
    library::Page result_;
    QVariantList rows_;
    QString indexWarning_;
    QString recoveryWarning_;
    QString notice_;
    bool busy_{};
    bool failed_{};
    int publications_{};
    qint64 duration_{};
    qint64 position_{};
};
} // namespace gcs
