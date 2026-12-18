#include <gcs/application/media/CapturePolicy.h>
#include <gcs/media/FileIdentity.h>
#include <gcs/media/RecordingPorts.h>

#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QStorageInfo>

#include <algorithm>
#include <atomic>
#include <cerrno>
#include <utility>

#ifdef Q_OS_LINUX
#include <dirent.h>
#include <fcntl.h>
#include <sys/file.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <unistd.h>
#endif

namespace gcs::video
{
#ifdef Q_OS_LINUX
namespace
{
using namespace std::chrono_literals;

class Fd final
{
public:
    Fd() = default;
    Fd(const Fd&) = delete;
    Fd& operator=(const Fd&) = delete;
    ~Fd()
    {
        close();
    }
    bool close()
    {
        return value < 0 || ::close(std::exchange(value, -1)) == 0;
    }
    int value{-1};
};

bool same(const struct stat& a, const struct stat& b)
{
    return a.st_dev == b.st_dev && a.st_ino == b.st_ino;
}

class LocalOutput final : public Output
{
public:
    CaptureError prepare(const Destination& destination, const std::string& id) override;
    int descriptor() const override
    {
        return file_.value;
    }
    CaptureError grant(std::uint64_t bytes) override;
    bool warning() const override
    {
        return warning_.load();
    }
    CaptureError seal(std::uint64_t& bytes) override;
    CaptureError publish() override;
    bool abandon() override;
    std::string publishedIdentity() const override
    {
        return revision_;
    }

private:
    bool current() const;
    bool ownsStage() const;
    bool reconcile();
    CaptureError check();
    std::string revision_;
    Fd dir_;
    Fd file_;
    QByteArray path_;
    struct stat directory_{};
    struct stat identity_{};
    struct stat sealed_{};
    std::string stage_;
    std::string final_;
    std::uint64_t previous_{};
    std::uint64_t limit_{};
    std::uint64_t credit_{};
    Clock::time_point nextCheck_;
    std::atomic_bool warning_{};
};

bool supported(const QString& path)
{
    const QDir directory(path);
    if (directory.isRoot() || directory.canonicalPath() != path)
        return false;
    const auto fs = QStorageInfo(path).fileSystemType();
    if (fs != "ext4" && fs != "ext3" && fs != "xfs" && fs != "btrfs" && fs != "overlay" &&
        fs != "tmpfs" && fs != "zfs")
        return false;
    return true;
}

bool LocalOutput::current() const
{
    struct stat now{};
    return ::lstat(path_.constData(), &now) == 0 && same(now, directory_);
}

bool LocalOutput::ownsStage() const
{
    struct stat now{};
    return ::fstatat(dir_.value, stage_.c_str(), &now, AT_SYMLINK_NOFOLLOW) == 0 &&
           same(identity_, now) && now.st_nlink == 1;
}

bool LocalOutput::reconcile()
{
    // Keep the lock for the whole attempt. Count direct files, including abandoned partials.
    const int copy = ::dup(dir_.value);
    if (copy < 0)
        return false;
    auto* list = ::fdopendir(copy);
    if (!list) {
        ::close(copy);
        return false;
    }
    std::unique_ptr<DIR, void (*)(DIR*)> guard(list, [](DIR* d) { ::closedir(d); });
    for (int n = 0; n < 10002; ++n) {
        errno = 0;
        const auto* entry = ::readdir(list);
        if (!entry)
            return errno == 0;
        const std::string_view key(entry->d_name);
        if (key == "." || key == "..")
            continue;
        struct stat item{};
        if (::fstatat(dir_.value, entry->d_name, &item, AT_SYMLINK_NOFOLLOW) ||
            !S_ISREG(item.st_mode))
            return false;
        previous_ += std::min<std::uint64_t>(videoQuota, static_cast<std::uint64_t>(item.st_size));
        if (previous_ >= videoQuota)
            return true;
    }
    return false;
}

CaptureError LocalOutput::prepare(const Destination& destination, const std::string& id)
{
    const auto& selected = destination.directory;
    if (selected.empty() || selected.front() != '/' || selected.starts_with("//") ||
        selected.find('\0') != std::string::npos || id.size() != 36 ||
        id.find_first_not_of("0123456789abcdef-") != std::string::npos)
        return CaptureError::Access;
    auto path = QString::fromStdString(selected);
    while (path.size() > 1 && path.endsWith('/'))
        path.chop(1);
    if (destination.createDirectory && !QDir().mkpath(path))
        return CaptureError::Access;
    if (!supported(path))
        return CaptureError::Access;
    path_ = QFile::encodeName(path);
    dir_.value = ::open(path_.constData(), O_DIRECTORY | O_RDONLY | O_CLOEXEC | O_NOFOLLOW);
    if (dir_.value < 0 || ::fstat(dir_.value, &directory_) || !current())
        return CaptureError::Access;
    if (::flock(dir_.value, LOCK_EX | LOCK_NB))
        return CaptureError::Busy;
    struct rlimit limits{};
    if (::getrlimit(RLIMIT_FSIZE, &limits) || !reconcile())
        return CaptureError::Access;
    limit_ = std::min<std::uint64_t>(videoQuota, limits.rlim_cur);
    stage_ = id + ".partial";
    final_ = id + ".webm";
    file_.value = ::openat(dir_.value, stage_.c_str(),
                           O_RDWR | O_CREAT | O_EXCL | O_NOFOLLOW | O_CLOEXEC, 0600);
    if (file_.value < 0)
        return errno == ENOSPC ? CaptureError::Space : CaptureError::Access;
    if (::fstat(file_.value, &identity_))
        return CaptureError::Access;
    return check();
}

CaptureError LocalOutput::check()
{
    struct statvfs space{};
    struct stat file{};
    if (!current() || !ownsStage() || ::fstatvfs(dir_.value, &space) ||
        ::fstat(file_.value, &file) || !space.f_frsize)
        return CaptureError::Access;
    const auto available = static_cast<std::uint64_t>(space.f_bavail) * space.f_frsize;
    const auto written = static_cast<std::uint64_t>(file.st_size);
    const auto result = admit(available, previous_ + written, limit_ - std::min(limit_, written));
    if (result == Space::Denied)
        return CaptureError::Space;
    warning_ = result == Space::Warning;
    credit_ = writeWindow;
    nextCheck_ = Clock::now() + 1s;
    return CaptureError::None;
}

CaptureError LocalOutput::grant(std::uint64_t bytes)
{
    if (bytes > writeWindow)
        return CaptureError::Overload;
    if (bytes > credit_ || Clock::now() >= nextCheck_) {
        const auto status = check();
        if (status != CaptureError::None)
            return status;
    }
    credit_ -= bytes;
    return CaptureError::None;
}

CaptureError LocalOutput::seal(std::uint64_t& bytes)
{
    if (!current() || !ownsStage() || ::fsync(file_.value) || ::fstat(file_.value, &sealed_) ||
        !file_.close())
        return CaptureError::Finalization;
    file_.value =
        ::openat(dir_.value, stage_.c_str(), O_RDONLY | O_NOFOLLOW | O_NONBLOCK | O_CLOEXEC);
    struct stat reader{};
    if (file_.value < 0 || ::fstat(file_.value, &reader) || !same(reader, identity_) ||
        reader.st_size <= 0 || reader.st_size != sealed_.st_size)
        return CaptureError::Validation;
    bytes = static_cast<std::uint64_t>(reader.st_size);
    return CaptureError::None;
}

CaptureError LocalOutput::publish()
{
    struct stat now{};
    if (!current() || !ownsStage() || ::fstat(file_.value, &now) || !same(now, sealed_) ||
        now.st_size != sealed_.st_size || now.st_mtim.tv_sec != sealed_.st_mtim.tv_sec ||
        now.st_mtim.tv_nsec != sealed_.st_mtim.tv_nsec || !file_.close() ||
        ::renameat2(dir_.value, stage_.c_str(), dir_.value, final_.c_str(), RENAME_NOREPLACE) ||
        ::fsync(dir_.value) || !current() ||
        ::fstatat(dir_.value, final_.c_str(), &now, AT_SYMLINK_NOFOLLOW) || !same(now, sealed_) ||
        now.st_nlink != 1 || now.st_size != sealed_.st_size ||
        now.st_mtim.tv_sec != sealed_.st_mtim.tv_sec ||
        now.st_mtim.tv_nsec != sealed_.st_mtim.tv_nsec)
        return CaptureError::Publication;
    revision_ = fileIdentity(now).toStdString();
    return CaptureError::None;
}

bool LocalOutput::abandon()
{
    if (file_.value < 0)
        return true;
    struct stat file{};
    const bool empty = ::fstat(file_.value, &file) == 0 && file.st_size == 0;
    const bool closed = file_.close();
    return closed && (!empty || (ownsStage() && ::unlinkat(dir_.value, stage_.c_str(), 0) == 0));
}
} // namespace
#endif

qint64 diskAvailable(const QString& directory, bool create)
{
#ifdef Q_OS_LINUX
    if (directory.isEmpty() || !QDir::isAbsolutePath(directory))
        return -1;
    // Show free space on the containing volume. Directory creation belongs to
    // the explicit writer request and never happens during a preview or a probe.
    auto path = QDir(directory).absolutePath();
    if (create) {
        while (!QFileInfo::exists(path)) {
            const auto next = QFileInfo(path).absolutePath();
            if (next == path)
                return -1;
            path = next;
        }
    }
    if (!supported(path) || !QFileInfo(path).isWritable())
        return -1;
    const QStorageInfo storage(path);
    if (storage.isValid() && storage.isReady() && !storage.isReadOnly())
        return storage.bytesAvailable();
#else
    Q_UNUSED(directory)
    Q_UNUSED(create)
#endif
    return -1;
}

std::unique_ptr<Output> localOutput()
{
#ifdef Q_OS_LINUX
    return std::make_unique<LocalOutput>();
#else
    return {};
#endif
}
} // namespace gcs::video
