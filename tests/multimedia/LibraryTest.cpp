#include <QtCore/QDir>
#include <QtCore/QTemporaryDir>
#include <QtCore/QUuid>
#include <QtTest/QTest>
#include <gcs/library/Library.h>
#include <gcs/media/GStreamer.h>
#include <gcs/media/RecordingPorts.h>
#include <unistd.h>

using namespace gcs;
using namespace gcs::library;

namespace
{
Request scan()
{
    Request r;
    r.scan = true;
    return r;
}
Request action(Task task, const Item& item, QString directory = {})
{
    Request r;
    r.task = task;
    r.selected = item;
    r.folder = std::move(directory);
    return r;
}
QByteArray contents(const QString& path)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly))
        return {};
    return f.readAll();
}
} // namespace

class LibraryTest final : public QObject
{
    Q_OBJECT
private slots:
    void init()
    {
        QTest::failOnWarning(QRegularExpression(".*"));
    }
    void restartReview()
    {
        QTemporaryDir root, data;
        QVERIFY(root.isValid() && data.isValid());
        const auto id = QStringLiteral("1b62ab39-a507-4225-84f0-212a5a62d53a");
        for (const auto* suffix : {".partial", ".webm", ".removing"})
            QVERIFY(QFile::copy("fixture.webm", root.filePath(id + suffix)));
        QVERIFY(QFile::copy("fixture.webm", root.filePath("other.partial")));
        Request recover;
        recover.task = Task::Recover;
        for (int restart = 0; restart < 2; ++restart) {
            Library lib(root.path(), data.path(), video::makeGStreamer());
            const auto result = lib.run(recover);
            QVERIFY2(result.error.isEmpty(), qPrintable(result.error));
            QCOMPARE(result.reviewCount, 3);
            QCOMPARE(lib.posters()->image(id).isNull(), true);
            const auto page = lib.run(scan()).page;
            QCOMPARE(page.total, 1);
            QVERIFY(!page.items.front().owned);
            QCOMPARE(QDir(root.path()).entryList(QDir::Files).size(), 4);
        }
        Library unavailable(root.path() + "/absent", data.path(), video::makeGStreamer());
        QVERIFY(!unavailable.run(recover).error.isEmpty());
        Library blocked(root.path(), root.filePath("other.partial"), video::makeGStreamer());
        QVERIFY(!blocked.run(recover).error.isEmpty());
        QCOMPARE(QDir(root.path()).entryList(QDir::Files).size(), 4);
    }
    void largeFolder()
    {
        QTemporaryDir root, data;
        Library lib(root.path(), data.path(), video::makeGStreamer());
        for (int i = 0; i < maxItems; ++i) {
            QFile f(root.filePath(QStringLiteral("movie-%1.webm").arg(i, 5, 10, QChar('0'))));
            QVERIFY(f.open(QIODevice::WriteOnly));
            if (i == 101)
                QCOMPARE(f.write("invalid"), 7);
        }
        auto request = scan();
        request.order = Order::Name;
        QElapsedTimer timer;
        timer.start();
        auto reply = lib.run(request);
        qInfo("Initial scan and first page of %d files: %lld ms", maxItems,
              static_cast<long long>(timer.elapsed()));
        QVERIFY2(reply.error.isEmpty(), qPrintable(reply.error));
        QCOMPARE(reply.page.total, maxItems);
        QCOMPARE(reply.page.items.size(), pageSize);
        QCOMPARE(reply.page.items.front().name, "movie-00000.webm");
        QVERIFY(!reply.page.items.front().issue.empty());
        request.scan = false;
        request.page = 9000;
        reply = lib.run(request);
        QCOMPARE(reply.page.index, (maxItems - 1) / pageSize);
        QCOMPARE(reply.page.items.back().name, "movie-09999.webm");
        request.page = 0;
        request.order = Order::Largest;
        reply = lib.run(request);
        QCOMPARE(reply.page.items.front().name, "movie-00101.webm");
        request.search = "MOVIE-00101";
        QCOMPARE(lib.run(request).page.total, 1);
        request.search = "%";
        QCOMPARE(lib.run(request).page.total, 0);
        QFile overflow(root.filePath("overflow.webm"));
        QVERIFY(overflow.open(QIODevice::WriteOnly));
        QVERIFY(!lib.run(scan()).error.isEmpty());
        QCOMPARE(lib.run({}).page.total, maxItems);
        QVERIFY(QFile::remove(root.filePath("movie-00101.webm")));
        request.search = "overflow";
        request.scan = true;
        QCOMPARE(lib.run(request).page.total, 1);
        QCOMPARE(lib.run({}).page.total, maxItems);
    }
    void inspectAndExport()
    {
        QTemporaryDir root, data, out;
        const auto path = root.filePath("Walk.webm");
        QVERIFY(QFile::copy("fixture.webm", path));
        QVERIFY(QFile::copy("fixture.webm", root.filePath("other.partial")));
        QVERIFY(QFile::copy("fixture.webm", root.filePath("notes.txt")));
        QVERIFY(QFile::link(path, root.filePath("alias.webm")));
        Library lib(root.path(), data.path(), video::makeGStreamer());
        const auto reply = lib.run(scan());
        QVERIFY2(reply.error.isEmpty(), qPrintable(reply.error));
        QCOMPARE(reply.page.total, 1);
        auto item = reply.page.items.at(0);
        QVERIFY2(item.issue.empty(), item.issue.c_str());
        QCOMPARE(item.codec, "VP8");
        QCOMPARE(item.width, 320);
        QCOMPARE(item.height, 180);
        QVERIFY(item.durationMs >= 950 && item.durationMs <= 1100);
        QVERIFY(item.utcMs > 0);
        QCOMPARE(item.bytes, QFileInfo(path).size());
        QVERIFY(!lib.posters()->image(QString::fromStdString(item.poster)).isNull());
        QVERIFY(!item.owned);
        item.owned = true;
        QVERIFY(!lib.run(action(Task::Remove, item)).error.isEmpty());
        QVERIFY(QFile::exists(path));
        const auto copy = action(Task::Export, item, out.path());
        QVERIFY(lib.run(copy).error.isEmpty());
        QCOMPARE(contents(out.filePath("Walk.webm")), contents(path));
        QVERIFY(!lib.run(copy).error.isEmpty());
        QVERIFY(!lib.run(action(Task::Export, item, root.path())).error.isEmpty());
        QVERIFY(!lib.run(action(Task::Export, item, out.filePath("missing"))).error.isEmpty());
        QVERIFY(QFile::setPermissions(path, QFileDevice::WriteOwner));
        QVERIFY(!lib.run(action(Task::Play, item)).error.isEmpty());
        QVERIFY(!lib.run(scan()).page.items.at(0).issue.empty());
        QVERIFY(QFile::setPermissions(path, QFileDevice::ReadOwner | QFileDevice::WriteOwner));
        QVERIFY(QFile::remove(path));
        QVERIFY(!lib.run(action(Task::Export, item, out.path())).error.isEmpty());
        QCOMPARE(lib.run(scan()).page.total, 0);
        QVERIFY(QFile::exists(root.filePath("other.partial")));
    }
    void publicationAndRestart()
    {
        QTemporaryDir root, data;
        auto output = video::localOutput();
        video::Artifact artifact;
        artifact.id = QUuid::createUuid().toString(QUuid::WithoutBraces).toStdString();
        artifact.createdUtc = "2026-01-01T03:04:05.000Z";
        artifact.duration = std::chrono::seconds(1);
        artifact.source.width = 320;
        artifact.source.height = 180;
        const video::Destination dest{root.path().toStdString(), video::Profile::WebmVp8};
        QCOMPARE(output->prepare(dest, artifact.id), video::CaptureError::None);
        const auto bytes = contents("fixture.webm");
        QVERIFY(!bytes.isEmpty());
        QCOMPARE(::write(output->descriptor(), bytes.constData(),
                         static_cast<std::size_t>(bytes.size())),
                 bytes.size());
        QCOMPARE(output->seal(artifact.bytes), video::CaptureError::None);
        QCOMPARE(output->publish(), video::CaptureError::None);
        artifact.identity = output->publishedIdentity();
        output.reset();
        const QString path = root.filePath(QString::fromStdString(artifact.id) + ".webm");
        Request publication;
        publication.task = Task::Publish;
        publication.artifact = artifact;
        {
            Library first(root.path(), data.path(), video::makeGStreamer());
            QVERIFY(first.run(publication).error.isEmpty());
            QVERIFY(first.run(publication).error.isEmpty());
        }
        Library restarted(root.path(), data.path(), video::makeGStreamer());
        auto reply = restarted.run(scan());
        QCOMPARE(reply.page.total, 1);
        const auto selection = reply.page.items.at(0);
        QVERIFY(selection.owned);
        QCOMPARE(selection.durationMs, 1000);
        QCOMPARE(selection.utcMs, QDateTime::fromString(QString::fromStdString(artifact.createdUtc),
                                                        Qt::ISODateWithMs)
                                      .toMSecsSinceEpoch());
        auto lock = video::localOutput();
        QCOMPARE(
            lock->prepare(dest, QUuid::createUuid().toString(QUuid::WithoutBraces).toStdString()),
            video::CaptureError::None);
        QVERIFY(!restarted.run(action(Task::Remove, selection)).error.isEmpty());
        QVERIFY(lock->abandon());
        lock.reset();
        QVERIFY(QFile::remove(path));
        reply = restarted.run(scan());
        QCOMPARE(reply.page.total, 1);
        QVERIFY(!reply.page.items.at(0).issue.empty());
        QVERIFY(QFile::copy("fixture.webm", path));
        QVERIFY(!restarted.run(action(Task::Remove, selection)).error.isEmpty());
        QVERIFY(!restarted.run(publication).error.isEmpty());
        reply = restarted.run(scan());
        QVERIFY(!reply.page.items.at(0).owned);
        QVERIFY(QFile::exists(path));
    }
    void invalidIndexAndCache()
    {
        QTemporaryDir root, data;
        QFile broken(data.filePath("recordings-v1.sqlite"));
        QVERIFY(broken.open(QIODevice::WriteOnly));
        QVERIFY(broken.write(QByteArray(8192, 'x')) > 0);
        broken.close();
        Library lib(root.path(), data.path(), video::makeGStreamer());
        QVERIFY(!lib.run(scan()).error.isEmpty());
        QCOMPARE(broken.size(), 8192);
        Posters posters;
        QImage image(384, 216, QImage::Format_RGB32);
        for (int i = 0; i < 50; ++i)
            posters.add(QString::number(i), image);
        QVERIFY(posters.image("37").isNull());
        QVERIFY(!posters.image("38").isNull());
        posters.clear();
        QVERIFY(posters.image("49").isNull());
    }
};
QTEST_GUILESS_MAIN(LibraryTest)
#include "LibraryTest.moc"
