#include "MapStorage.h"
#include <QtConcurrent/QtConcurrentRun>
#include <QtCore/QCoreApplication>
#include <QtCore/QDir>
#include <QtCore/QFileInfo>
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>
#include <QtCore/QStandardPaths>
#include <cmath>
#include <gcs/infrastructure/SettingsFile.h>
#include <limits>

namespace gcs
{
namespace
{
bool store(const QString& path, Viewport camera)
{
    if (path.isEmpty() || !QDir().mkpath(QFileInfo(path).absolutePath()))
        return false;
    const auto bytes = QJsonDocument(QJsonObject{{"version", 1},
                                                 {"longitude", camera.lon},
                                                 {"latitude", camera.lat},
                                                 {"zoom", camera.zoom},
                                                 {"bearing", camera.bearing}})
                           .toJson();
    return writeSettingsFile(path, bytes);
}
} // namespace

MapStorage::MapStorage(QObject* parent) : QObject(parent)
{
    connect(qApp, &QCoreApplication::aboutToQuit, this, &MapStorage::save);
    monitor_.setInterval(5000);
    connect(&monitor_, &QTimer::timeout, this, [this] {
        if (!budget_.isRunning()) {
            checkGeneration_ = monitorGeneration_;
            budget_.setFuture(QtConcurrent::run(cacheWithinBudget, cachePath(), loadingEconomy_));
        }
    });
    connect(&budget_, &QFutureWatcher<bool>::finished, this, [this] {
        if (monitor_.isActive() && checkGeneration_ == monitorGeneration_ && !budget_.result()) {
            monitor_.stop();
            emit unsafeCache();
        }
    });
    debounce_.setSingleShot(true);
    debounce_.setInterval(400);
    connect(&debounce_, &QTimer::timeout, this, &MapStorage::save);
    connect(&read_, &QFutureWatcher<Loaded>::finished, this, [this] {
        const auto data = read_.result();
        started_ = false;
        if (!initialized_) {
            camera_ = data.camera;
            writable_ = data.writable;
            initialized_ = true;
        }
        auto& cache = caches_[loadingEconomy_];
        if (data.cache.lock && !cache.lock)
            cache = data.cache;
        else
            cache.path = data.cache.path;
        if (economy_ != loadingEconomy_) {
            prepare(economy_);
            return;
        }
        ready_ = true;
        emit prepared();
    });
    connect(&write_, &QFutureWatcher<bool>::finished, this, [this] {
        writable_ = write_.result();
        emit storageChanged();
        if (dirty_ && writable_)
            save();
    });
}

MapStorage::~MapStorage()
{
    monitor_.stop();
    budget_.waitForFinished();
    read_.waitForFinished();
    write_.waitForFinished();
    if (dirty_ && writable_)
        store(path_, camera_);
}

void MapStorage::monitor(bool active)
{
    ++monitorGeneration_;
    if (active)
        monitor_.start();
    else
        monitor_.stop();
}

void MapStorage::prepare(bool economy)
{
    economy_ = economy;
    if (started_)
        return;
    started_ = true;
    loadingEconomy_ = economy;
    ready_ = false;
    const QString config = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    if (!config.isEmpty())
        path_ = QDir(config).filePath("map.json");
    read_.setFuture(QtConcurrent::run([path = path_, lock = cache().lock, economy] {
        Loaded data;
        data.cache = admitCache(lock, economy);
        QFile file(path);
        if (!file.exists()) {
            data.writable = !path.isEmpty();
            return data;
        }
        data.writable = false;
        if (QFileInfo(file).isSymLink() || !QFileInfo(file).isFile() ||
            !file.open(QIODevice::ReadOnly))
            return data;
        const auto bytes = file.read(4097);
        if (bytes.size() > 4096)
            return data;
        const auto json = QJsonDocument::fromJson(bytes).object();
        const auto number = [&](const char* key) {
            return json.value(key).toDouble(std::numeric_limits<double>::quiet_NaN());
        };
        const Viewport camera{number("longitude"), number("latitude"), number("zoom"),
                              number("bearing")};
        if (json.value("version").toInt() == 1 && std::abs(camera.lon) <= 180 &&
            std::abs(camera.lat) <= 85.05112878 && camera.zoom >= 0 && camera.zoom <= 22 &&
            std::abs(camera.bearing) <= 360) {
            data.camera = camera;
            data.writable = true;
        }
        return data;
    }));
}
void MapStorage::remember(Viewport camera)
{
    if (!ready_ || camera == camera_)
        return;
    camera_ = camera;
    dirty_ = true;
    if (writable_)
        debounce_.start();
}
void MapStorage::save()
{
    if (!dirty_ || !writable_ || write_.isRunning())
        return;
    dirty_ = false;
    write_.setFuture(QtConcurrent::run(store, path_, camera_));
}
} // namespace gcs
