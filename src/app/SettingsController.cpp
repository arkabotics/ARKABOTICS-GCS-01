#include <gcs/SettingsController.h>

#include <QtConcurrent/QtConcurrentRun>

#include <utility>

namespace gcs
{
namespace
{
HardwareCapabilities safeProbe(const HardwareProbe& probe)
{
    try {
        return probe();
    } catch (...) {
        // Unknown readings are displayed as unavailable and never as healthy zeros.
        qWarning("Hardware probe failed");
        return {};
    }
}
} // namespace

SettingsController::SettingsController(std::shared_ptr<const SettingsRepository> store,
                                       HardwareProbe probe)
    : store_(std::move(store)), probe_(std::move(probe))
{
    timer_.setSingleShot(true);
    connect(&timer_, &QTimer::timeout, this, &SettingsController::refresh);
    connect(&measurement_, &QFutureWatcher<HardwareCapabilities>::finished, this, [this] {
        measuring_ = false;
        auto data = measurement_.result();
        // Dynamic readings never reselect a profile during the session.
        hardware_.availableMiB = data.availableMiB;
        hardware_.storageFreeMiB = data.storageFreeMiB;
        hardware_.temperatureC = data.temperatureC;
        hardware_.thermalZone = std::move(data.thermalZone);
        model_.publishHardware(hardware_);
        schedule();
    });
    connect(&write_, &QFutureWatcher<StoredSettings>::finished, this,
            &SettingsController::finishSave);
    connect(&model_, &SettingsModel::monitoringRequested, this, [this](bool visible) {
        monitoring_ = visible;
        schedule();
    });
    connect(&model_, &SettingsModel::refreshRequested, this, &SettingsController::refresh);
    connect(&model_, &SettingsModel::profileRequested, this, [this](int index) {
        if (locked() || stored_.status == StoreStatus::Invalid || index < 0 ||
            index > static_cast<int>(PerformanceProfile::Custom)) {
            return;
        }
        draft_.profile = static_cast<PerformanceProfile>(index);
        error_.clear();
        publish();
    });
    connect(&model_, &SettingsModel::optionRequested, this, &SettingsController::edit);
    connect(&model_, &SettingsModel::applyRequested, this, &SettingsController::save);
    connect(&model_, &SettingsModel::discardRequested, this, [this] {
        if (!locked()) {
            draft_ = applied_;
            resetting_ = false;
            error_.clear();
            publish();
        }
    });
    connect(&model_, &SettingsModel::defaultsRequested, this, [this] {
        if (!locked()) {
            draft_ = {};
            resetting_ = stored_.status == StoreStatus::Invalid;
            error_.clear();
            publish();
        }
    });
}

void SettingsController::start(std::optional<PerformanceProfile> overrideProfile)
{
    if (started_) {
        return;
    }
    started_ = true;
    connect(&startup_, &QFutureWatcher<Startup>::finished, this, [this, overrideProfile] {
        auto initial = startup_.result();
        hardware_ = std::move(initial.hardware);
        stored_ = std::move(initial.stored);
        applied_ = stored_.value;
        if (overrideProfile) {
            override_ = true;
            applied_.profile = *overrideProfile;
        }
        draft_ = applied_;
        recommendation_ = recommend(hardware_);
        const auto desired = configuration(applied_, recommendation_);
        if (desired.backend == Backend::Software &&
            hardware_.softwareBackend == Support::Supported) {
            launched_ = Backend::Software;
        }
        initialized_ = true;
        publish();
        model_.publishHardware(hardware_);
        emit ready();
    });
    startup_.setFuture(QtConcurrent::run([store = store_, probe = probe_] {
        Startup initial;
        try {
            initial.stored = store->load();
        } catch (...) {
            initial.stored.status = StoreStatus::Unavailable;
        }
        initial.hardware = safeProbe(probe);
        return initial;
    }));
}

bool SettingsController::locked() const
{
    return !initialized_ || closing_ || saving_ || stored_.status == StoreStatus::Newer ||
           stored_.status == StoreStatus::TooLarge || stored_.status == StoreStatus::Unavailable;
}

bool SettingsController::dirty() const
{
    if (stored_.status == StoreStatus::Invalid)
        return resetting_;
    return draft_ != applied_ || resetting_ || stored_.status == StoreStatus::Migrated ||
           (override_ && draft_ != stored_.value);
}

void SettingsController::edit(int option, int value)
{
    if (locked() || stored_.status == StoreStatus::Invalid || option < 0 ||
        option > SettingsModel::Diagnostics || value < 0 || value > 2) {
        return;
    }
    if (value == 2 && option != SettingsModel::Persistence &&
        option != SettingsModel::Diagnostics) {
        return;
    }
    auto c = configuration(draft_, recommendation_);
    const bool on = value == 1;
    switch (static_cast<SettingsModel::Option>(option)) {
    case SettingsModel::Motion:
        c.animations = on;
        break;
    case SettingsModel::Effects:
        c.translucent = on;
        break;
    case SettingsModel::Overlay:
        c.detailed = on;
        break;
    case SettingsModel::BackendChoice:
        if (on && hardware_.softwareBackend != Support::Supported) {
            error_ = tr("Software rendering is unavailable on this platform.");
            publish();
            return;
        }
        c.backend = static_cast<Backend>(value);
        break;
    case SettingsModel::Power:
        c.powerSaving = on;
        break;
    case SettingsModel::Persistence:
        c.retention = static_cast<Retention>(value);
        break;
    case SettingsModel::Preview:
        c.keepPreview = on;
        break;
    case SettingsModel::Workspace:
        c.keepSetup = on;
        break;
    case SettingsModel::Diagnostics:
        c.sampling = static_cast<Sampling>(value);
        break;
    }
    draft_ = {PerformanceProfile::Custom, c};
    error_.clear();
    publish();
}

void SettingsController::save()
{
    if (locked() || !dirty() || !valid(draft_) ||
        (stored_.status == StoreStatus::Invalid && !resetting_)) {
        return;
    }
    saving_ = true;
    error_.clear();
    publish();
    write_.setFuture(QtConcurrent::run(
        [store = store_, pending = draft_, revision = stored_.revision, repair = resetting_] {
            try {
                return store->save(pending, revision, repair);
            } catch (...) {
                return StoredSettings{{}, StoreStatus::Unavailable, {}};
            }
        }));
}

void SettingsController::finishSave()
{
    auto result = write_.result();
    saving_ = false;
    if (result.status == StoreStatus::Ready && result.value == draft_) {
        stored_ = std::move(result);
        applied_ = draft_;
        resetting_ = false;
        override_ = false;
    } else {
        error_ = result.status == StoreStatus::Conflict
                     ? tr("Preferences changed elsewhere. Restart to reload.")
                     : tr("Save failed. Previous settings remain active. Check storage and retry.");
    }
    publish();
    emit settled();
}

QString SettingsController::statusMessage() const
{
    if (!error_.isEmpty())
        return error_;
    if (saving_)
        return tr("Saving preferences…");
    switch (stored_.status) {
    case StoreStatus::Invalid:
        return resetting_ ? tr("Apply to back up the damaged file and restore Auto.")
                          : tr("Invalid preferences. Restore defaults to recover.");
    case StoreStatus::Newer:
        return tr("Newer settings version. Preferences are read-only.");
    case StoreStatus::TooLarge:
        return tr("Settings exceed 64 KiB. File preserved, changes disabled.");
    case StoreStatus::Unavailable:
        return tr("Preferences unavailable. Check file permissions and restart.");
    case StoreStatus::Migrated:
        return tr("Legacy preferences loaded. Apply to upgrade.");
    default:
        break;
    }
    if (override_ && draft_ == applied_ && dirty())
        return tr("Launch override. Apply to save this profile.");
    if (dirty())
        return tr("Unsaved changes");
    return tr("All changes applied");
}

void SettingsController::publish()
{
    const auto plan = resolve(applied_, recommendation_, hardware_.softwareBackend, launched_);
    const auto pending = resolve(draft_, recommendation_, hardware_.softwareBackend, launched_);
    const bool changed = effective_ != plan.effective;
    effective_ = plan.effective;
    const bool mismatch =
        observed_ && launched_ == Backend::Software && hardware_.renderer != Renderer::Software;
    auto message = statusMessage();
    bool warning =
        !error_.isEmpty() || stored_.status == StoreStatus::Invalid || (locked() && !saving_);
    if (!warning && !saving_ && (pending.backendUnavailable || mismatch)) {
        message = tr("Requested renderer unavailable. Check the active graphics path.");
        warning = true;
    }
    // Show capped values for power saving, but the requested backend for the next launch.
    auto choices = pending.effective;
    choices.backend = pending.requested.backend;
    model_.publish({.draft = draft_.profile,
                    .active = plan.selected,
                    .requested = applied_.profile,
                    .recommended = recommendation_.profile,
                    .reason = recommendation_.reason,
                    .choices = choices,
                    .effective = effective_,
                    .message = message,
                    .warning = warning,
                    .dirty = dirty(),
                    .canDiscard = draft_ != applied_ || resetting_,
                    .busy = saving_,
                    .locked = locked(),
                    .resetOnly = stored_.status == StoreStatus::Invalid,
                    .restart = pending.restartRequired,
                    .softwareAllowed = hardware_.softwareBackend == Support::Supported});
    if (changed) {
        schedule();
        emit configurationChanged();
    }
}

void SettingsController::schedule()
{
    timer_.stop();
    if (monitoring_ && !closing_ && !measuring_ && effective_.sampling != Sampling::Manual) {
        timer_.start(effective_.sampling == Sampling::OneSecond ? 1000 : 5000);
    }
}

void SettingsController::refresh()
{
    if (!monitoring_ || closing_ || measuring_)
        return;
    timer_.stop();
    measuring_ = true;
    measurement_.setFuture(QtConcurrent::run(safeProbe, probe_));
}

void SettingsController::shutdown()
{
    closing_ = true;
    timer_.stop();
}
} // namespace gcs
