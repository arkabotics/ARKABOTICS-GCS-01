#include <gcs/application/media/CapturePolicy.h>
#include <gcs/media/RecordingPorts.h>
#include <gcs/media/WindowsFile.h>

#include <QtCore/QDirIterator>
#include <QtCore/QLockFile>
#include <QtCore/QUuid>
#include <algorithm>
#include <cstring>

namespace gcs::video
{
namespace
{
bool supported(const QString& root)
{
    const QDir dir(root);
    return dir.isAbsolute() && !dir.isRoot() && win::local(dir.filePath("check")) &&
           !QFileInfo(root).isSymLink() && QFileInfo(root).isWritable();
}

class WindowsOutput final : public Output
{
public:
    CaptureError prepare(const Destination& destination, const std::string& id) override;
    int descriptor() const override
    {
        return file_.handle();
    }
    CaptureError grant(std::uint64_t bytes) override;
    bool warning() const override
    {
        return warning_.load();
    }
    CaptureError seal(std::uint64_t& bytes) override;
    CaptureError publish() override;
    std::string publishedIdentity() const override
    {
        return revision_.toStdString();
    }
    bool abandon() override;

private:
    CaptureError check();
    QString root_, stage_, final_, revision_;
    std::unique_ptr<QLockFile> lock_;
    QFile file_;
    std::uint64_t previous_{}, credit_{};
    Clock::time_point nextCheck_{};
    std::atomic_bool warning_{};
};

CaptureError WindowsOutput::prepare(const Destination& destination, const std::string& id)
{
    root_ = QDir::fromNativeSeparators(QString::fromStdString(destination.directory));
    const auto stem = QString::fromStdString(id);
    const QUuid uuid(stem);
    if (uuid.isNull() || uuid.toString(QUuid::WithoutBraces) != stem || !win::local(root_) ||
        (destination.createDirectory && !QDir().mkpath(root_)) || !supported(root_))
        return CaptureError::Access;
    const QDir dir(root_);
    lock_ = std::make_unique<QLockFile>(dir.filePath(".arkabotics.lock"));
    lock_->setStaleLockTime(0);
    if (!lock_->tryLock())
        return lock_->error() == QLockFile::LockFailedError ? CaptureError::Busy
                                                            : CaptureError::Access;
    QDirIterator entries(root_,
                         QDir::AllEntries | QDir::Hidden | QDir::System | QDir::NoDotAndDotDot);
    unsigned count{};
    while (entries.hasNext()) {
        const auto item = entries.nextFileInfo();
        if (item.fileName() == ".arkabotics.lock")
            continue;
        if (++count > 10000 || !item.isFile() || item.isSymLink() || item.size() < 0)
            return CaptureError::Access;
        previous_ += static_cast<std::uint64_t>(item.size());
        if (previous_ >= videoQuota)
            return CaptureError::Space;
    }
    stage_ = dir.filePath(stem + ".partial");
    final_ = dir.filePath(stem + ".webm");
    if (!win::open(file_, stage_, win::Access::Create))
        return CaptureError::Access;
    return check();
}

CaptureError WindowsOutput::check()
{
    const auto available = diskAvailable(root_, false);
    const auto written = file_.size();
    if (available < 0 || written < 0)
        return CaptureError::Access;
    const auto decision = admit(static_cast<std::uint64_t>(available),
                                previous_ + static_cast<std::uint64_t>(written), videoQuota);
    if (decision == Space::Denied)
        return CaptureError::Space;
    warning_ = decision == Space::Warning;
    credit_ = writeWindow;
    nextCheck_ = Clock::now() + std::chrono::seconds(1);
    return CaptureError::None;
}

CaptureError WindowsOutput::grant(std::uint64_t bytes)
{
    if (bytes > writeWindow)
        return CaptureError::Overload;
    if (bytes > credit_ || Clock::now() >= nextCheck_) {
        if (const auto result = check(); result != CaptureError::None)
            return result;
    }
    credit_ -= bytes;
    return CaptureError::None;
}

CaptureError WindowsOutput::seal(std::uint64_t& bytes)
{
    if (!FlushFileBuffers(win::handle(descriptor())) || file_.size() <= 0)
        return CaptureError::Finalization;
    const auto before = win::identity(descriptor());
    bytes = static_cast<std::uint64_t>(file_.size());
    file_.close();
    if (file_.error() != QFileDevice::NoError || before.isEmpty() ||
        !win::open(file_, stage_, win::Access::Verify))
        return CaptureError::Finalization;
    revision_ = win::identity(descriptor());
    // NTFS can commit the last-write time only after the final writable handle closes.
    return before.section(':', 0, 4) == revision_.section(':', 0, 4) ? CaptureError::None
                                                                     : CaptureError::Validation;
}

CaptureError WindowsOutput::publish()
{
    // Rename the pinned, verified file by handle. A collision must never replace a file.
    if (revision_.isEmpty() || win::identity(descriptor()) != revision_)
        return CaptureError::Publication;
    const auto path = QDir::toNativeSeparators(final_).toStdWString();
    const auto bytes = static_cast<DWORD>(path.size() * sizeof(wchar_t));
    const auto capacity = static_cast<DWORD>(sizeof(FILE_RENAME_INFO) + bytes);
    auto storage = std::make_unique<unsigned char[]>(capacity);
    auto* info = reinterpret_cast<FILE_RENAME_INFO*>(storage.get());
    info->ReplaceIfExists = FALSE;
    info->RootDirectory = nullptr;
    info->FileNameLength = bytes;
    std::memcpy(info->FileName, path.data(), bytes);
    if (!SetFileInformationByHandle(win::handle(descriptor()), FileRenameInfo, info, capacity))
        return CaptureError::Publication;
    file_.close();
    if (file_.error() != QFileDevice::NoError || !win::open(file_, final_, win::Access::Read) ||
        win::identity(descriptor()) != revision_)
        return CaptureError::Publication;
    file_.close();
    return file_.error() == QFileDevice::NoError ? CaptureError::None : CaptureError::Publication;
}

bool WindowsOutput::abandon()
{
    if (!file_.isOpen())
        return true;
    bool ok = true;
    if (file_.size() == 0) {
        FILE_DISPOSITION_INFO disposition{TRUE};
        ok = SetFileInformationByHandle(win::handle(descriptor()), FileDispositionInfo,
                                        &disposition, sizeof(disposition)) != 0;
    }
    file_.close();
    return ok && file_.error() == QFileDevice::NoError;
}
} // namespace

qint64 diskAvailable(const QString& directory, bool create)
{
    auto root = QDir::fromNativeSeparators(directory);
    if (create && !QFileInfo::exists(root))
        root = QFileInfo(root).absolutePath();
    return supported(root) ? QStorageInfo(root).bytesAvailable() : -1;
}

std::unique_ptr<Output> localOutput()
{
    return std::make_unique<WindowsOutput>();
}
} // namespace gcs::video
