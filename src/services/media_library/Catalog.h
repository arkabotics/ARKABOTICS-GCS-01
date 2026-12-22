#pragma once
#include <QtSql/QSqlDatabase>
#include <gcs/library/Library.h>

namespace gcs::library
{
struct Revision {
    QString stamp;
    qint64 size{};
    qint64 modified{};
};

[[nodiscard]] bool eligible(const QString& name);
[[nodiscard]] Revision revision(const QString& path);
void checkFolder(const QString& path);
void eraseFile(const QString& root, const Item& item);
void exportFile(const QString& root, const Item& item, const QString& folder,
                const std::stop_token& stop);

class Catalog final
{
public:
    explicit Catalog(const QString& root);
    ~Catalog();
    Catalog(const Catalog&) = delete;
    Catalog& operator=(const Catalog&) = delete;
    void open(const QString& data);
    int scan(const std::stop_token& stop, bool review = false);
    void publish(const video::Artifact& artifact);
    [[nodiscard]] Page page(const Request& request) const;
    [[nodiscard]] Item resolve(const Item& selection) const;
    void inspected(const Item& item);
    void forget(const Item& item);

private:
    void upsert(const QString& name, const Revision& rev,
                const video::Artifact* artifact = nullptr);
    QString root_;
    QString scope_;
    QString connection_;
    QSqlDatabase db_;
};
} // namespace gcs::library
