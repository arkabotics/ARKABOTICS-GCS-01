#include <gcs/SettingsController.h>
#include <gcs/infrastructure/Preferences.h>

#include <QtCore/QFile>
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>
#include <QtCore/QTemporaryDir>
#include <QtTest/QSignalSpy>
#include <QtTest/QTest>

#include <atomic>

using namespace gcs;

namespace
{
HardwareCapabilities smallDevice()
{
    HardwareCapabilities data;
    data.logicalCores = 4;
    data.totalMiB = 4096;
    data.availableMiB = 2816;
    data.softwareBackend = Support::Supported;
    return data;
}

void put(const QString& name, const QByteArray& contents)
{
    QFile file(name);
    QVERIFY(file.open(QIODevice::WriteOnly));
    QCOMPARE(file.write(contents), contents.size());
}

void start(SettingsController& controller, std::optional<PerformanceProfile> profile = {})
{
    QSignalSpy spy(&controller, &SettingsController::ready);
    controller.start(profile);
    QVERIFY(QTest::qWaitFor([&] { return spy.count() == 1; }, 5000));
}

void apply(SettingsController& controller)
{
    QSignalSpy spy(&controller, &SettingsController::settled);
    controller.model().applyRequested();
    controller.model().applyRequested();
    QVERIFY(QTest::qWaitFor([&] { return spy.count() == 1; }, 5000));
}
} // namespace

class PerformanceTest final : public QObject
{
    Q_OBJECT
private slots:
    void recommendations()
    {
        using P = PerformanceProfile;
        QCOMPARE(recommend({}).profile, P::Efficiency);
        auto h = smallDevice();
        QCOMPARE(recommend(h).reason, Basis::LowMemory);
        h.totalMiB = 32768;
        h.availableMiB = 16384;
        h.logicalCores = 12;
        h.cpuQuota = 4;
        QCOMPARE(recommend(h).reason, Basis::LimitedCpu);
        h.cpuQuota.reset();
        QCOMPARE(recommend(h).profile, P::Efficiency);
        h.renderer = Renderer::Software;
        QCOMPARE(recommend(h).reason, Basis::Software);
        h.renderer = Renderer::OpenGL;
        QCOMPARE(recommend(h).profile, P::Balanced);
        h.acceleration = Support::Supported;
        QCOMPARE(recommend(h).profile, P::HighPerformance);
        h.availableMiB = 500;
        QCOMPARE(recommend(h).profile, P::Efficiency);
        for (const auto p : {P::Efficiency, P::Auto, P::HighPerformance, P::Balanced, P::Custom}) {
            QVERIFY(profileFromKey(profileKey(p)) == p);
        }
        QVERIFY(!profileFromKey("missing"));
    }

    void capabilitiesAndRestart()
    {
        PerformanceSettings request{PerformanceProfile::Custom, {}};
        request.custom.backend = Backend::Software;
        request.custom.powerSaving = true;
        request.custom.keepSetup = true;
        request.custom.sampling = Sampling::OneSecond;
        const auto missing = resolve(request, {}, Support::Unsupported, Backend::Platform);
        QVERIFY(missing.backendUnavailable);
        QVERIFY(!missing.restartRequired);
        QCOMPARE(missing.effective.backend, Backend::Platform);
        QCOMPARE(missing.requested.backend, Backend::Software);
        QCOMPARE(missing.effective.sampling, Sampling::Manual);
        QCOMPARE(missing.requested.sampling, Sampling::OneSecond);
        QVERIFY(!missing.effective.keepSetup && !missing.effective.keepPreview);
        const auto supported = resolve(request, {}, Support::Supported, Backend::Platform);
        QVERIFY(supported.restartRequired);
        QCOMPARE(supported.effective.backend, Backend::Platform);
        QVERIFY(valid(request));
    }

    void repositoryValidationAndMigration()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath("preferences.json");
        JsonSettings store(path);
        QCOMPARE(store.load().status, StoreStatus::Missing);
        put(path, R"({"version":1,"profile":"embedded-efficiency"})");
        auto legacy = store.load();
        QCOMPARE(legacy.status, StoreStatus::Migrated);
        QCOMPARE(legacy.value.profile, PerformanceProfile::Efficiency);
        auto upgraded = store.save(legacy.value, legacy.revision, false);
        QCOMPARE(upgraded.status, StoreStatus::Ready);
        QCOMPARE(store.load().value, legacy.value);
        QCOMPARE(store.save({}, legacy.revision, false).status, StoreStatus::Conflict);
        QFile file(path);
        QVERIFY(file.open(QIODevice::ReadOnly));
        auto doc = QJsonDocument::fromJson(file.readAll()).object();
        file.close();
        QCOMPARE(doc.value("version").toInt(), PerformanceSettings::schema);
        auto custom = doc.value("custom").toObject();
        for (const auto& bad :
             {QJsonValue(256), QJsonValue(1.1), QJsonValue(false), QJsonValue("x")}) {
            custom["retention"] = bad;
            doc["custom"] = custom;
            put(path, QJsonDocument(doc).toJson());
            QCOMPARE(store.load().status, StoreStatus::Invalid);
        }
        put(path, QByteArray(65537, 'x'));
        QCOMPARE(store.load().status, StoreStatus::TooLarge);
        QCOMPARE(store.save({}, {}, true).status, StoreStatus::Unavailable);
        put(path, R"({"version":99})");
        const auto newer = store.load();
        QCOMPARE(newer.status, StoreStatus::Newer);
        QCOMPARE(store.save({}, newer.revision, true).status, StoreStatus::Unavailable);
        QCOMPARE(store.load().revision, newer.revision);
    }

    void damagedSettingsNeedExplicitReset()
    {
        QTemporaryDir dir;
        const auto path = dir.filePath("broken.json");
        put(path, "broken");
        auto store = std::make_shared<JsonSettings>(path);
        SettingsController controller(store, smallDevice);
        start(controller);
        auto& model = controller.model();
        QVERIFY(model.warning() && model.resetOnly());
        model.profileRequested(2);
        QVERIFY(!model.dirty());
        model.defaultsRequested();
        QVERIFY(model.dirty());
        apply(controller);
        QVERIFY(!model.resetOnly());
        QFile backup(path + ".invalid");
        QVERIFY(backup.open(QIODevice::ReadOnly));
        QCOMPARE(backup.readAll(), QByteArray("broken"));
        QCOMPARE(store->load().value, PerformanceSettings{});
    }

    void saveRestartAndReset()
    {
        QTemporaryDir dir;
        const auto path = dir.filePath("settings.json");
        auto store = std::make_shared<JsonSettings>(path);
        SettingsController first(store, smallDevice);
        start(first);
        auto& model = first.model();
        QVERIFY(!first.effective().animations);
        model.profileRequested(-1);
        model.optionRequested(300, 1);
        model.optionRequested(SettingsModel::Motion, 2);
        model.optionRequested(SettingsModel::Persistence, 250);
        QVERIFY(!model.dirty());
        model.profileRequested(2);
        model.optionRequested(SettingsModel::Overlay, 0);
        model.optionRequested(SettingsModel::BackendChoice, 1);
        QCOMPARE(model.profile(), 4);
        QVERIFY(model.restart());
        QVERIFY(!QFile::exists(path));
        QVERIFY(!first.effective().animations);
        apply(first);
        QVERIFY(first.effective().animations && !first.effective().detailed);
        QCOMPARE(first.effective().backend, Backend::Platform);
        QVERIFY(model.restart() && !model.dirty());
        SettingsController second(store, smallDevice);
        start(second);
        QCOMPARE(second.effective().backend, Backend::Software);
        QVERIFY(!second.model().restart());
        QCOMPARE(second.model().profile(), 4);
        second.model().defaultsRequested();
        second.model().discardRequested();
        QCOMPARE(second.model().profile(), 4);
        second.model().defaultsRequested();
        apply(second);
        QCOMPARE(store->load().value, PerformanceSettings{});
        QVERIFY(second.model().restart());
        SettingsController overridden(store, smallDevice);
        start(overridden, PerformanceProfile::HighPerformance);
        QVERIFY(overridden.effective().keepSetup);
        QVERIFY(overridden.model().dirty() && !overridden.model().canDiscard());
        QCOMPARE(store->load().value.profile, PerformanceProfile::Auto);
    }

    void failedWriteDoesNotApply()
    {
        QTemporaryDir dir;
        const auto path = dir.filePath("settings.json");
        auto store = std::make_shared<JsonSettings>(path);
        SettingsController controller(store, smallDevice);
        start(controller);
        controller.model().profileRequested(3);
        put(path, R"({"version":1,"profile":"balanced"})");
        apply(controller);
        QVERIFY(controller.model().warning() && controller.model().dirty());
        QVERIFY(!controller.effective().keepSetup);
        QCOMPARE(store->load().value.profile, PerformanceProfile::Balanced);
    }

    void unavailableStorageAndRetry()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const auto parent = dir.filePath("config");
        auto store = std::make_shared<JsonSettings>(parent + "/settings.json");
        SettingsController controller(store, smallDevice);
        start(controller);
        auto& model = controller.model();
        model.profileRequested(3);
        put(parent, "blocks directory creation");
        apply(controller);
        QVERIFY(model.warning() && model.canDiscard());
        QVERIFY(!controller.effective().keepSetup);
        QVERIFY(QFile::rename(parent, dir.filePath("original")));
        apply(controller);
        QVERIFY(!model.warning() && !model.dirty());
        QVERIFY(controller.effective().keepSetup);
        QCOMPARE(store->load().value.profile, PerformanceProfile::HighPerformance);
    }

    void unsupportedAndReadOnly()
    {
        QTemporaryDir dir;
        const auto path = dir.filePath("settings.json");
        auto store = std::make_shared<JsonSettings>(path);
        PerformanceSettings custom{PerformanceProfile::Custom, {}};
        custom.custom.backend = Backend::Software;
        QCOMPARE(store->save(custom, {}, false).status, StoreStatus::Ready);
        SettingsController controller(store, [] { return HardwareCapabilities{}; });
        start(controller);
        QVERIFY(controller.model().warning());
        QVERIFY(!controller.model().softwareAllowed());
        QCOMPARE(controller.effective().backend, Backend::Platform);
        QCOMPARE(store->load().value, custom);
        controller.model().optionRequested(SettingsModel::BackendChoice, 0);
        QVERIFY(!controller.model().warning());
        controller.model().optionRequested(SettingsModel::BackendChoice, 1);
        QVERIFY(controller.model().warning());
        QCOMPARE(controller.model().choices().at(SettingsModel::BackendChoice), 0);
        put(path, R"({"version":99})");
        SettingsController reader(store, smallDevice);
        start(reader);
        reader.model().defaultsRequested();
        reader.model().applyRequested();
        QVERIFY(reader.model().locked() && reader.model().warning());
        QCOMPARE(store->load().status, StoreStatus::Newer);
    }

    void samplingIsBounded()
    {
        QTemporaryDir dir;
        auto store = std::make_shared<JsonSettings>(dir.filePath("settings.json"));
        auto calls = std::make_shared<std::atomic<int>>(0);
        SettingsController controller(store, [calls] {
            auto h = smallDevice();
            h.availableMiB = 2800 - 256 * ++(*calls);
            return h;
        });
        start(controller);
        auto& model = controller.model();
        QSignalSpy readings(&model, &SettingsModel::hardwareChanged);
        model.refreshRequested();
        QCOMPARE(calls->load(), 1);
        model.monitoringRequested(true);
        for (int i = 0; i < 200; ++i)
            model.refreshRequested();
        QVERIFY(QTest::qWaitFor([&] { return readings.count() == 1; }, 5000));
        QCOMPARE(calls->load(), 2);
        model.monitoringRequested(false);
        model.refreshRequested();
        QCOMPARE(calls->load(), 2);
        model.profileRequested(2);
        model.optionRequested(SettingsModel::Diagnostics, 2);
        apply(controller);
        QCOMPARE(controller.effective().sampling, Sampling::OneSecond);
        model.monitoringRequested(true);
        QVERIFY(QTest::qWaitFor([&] { return readings.count() == 2; }, 4500));
        model.monitoringRequested(false);
        QCOMPARE(calls->load(), 3);
        model.optionRequested(SettingsModel::Power, 1);
        QCOMPARE(model.choices().at(SettingsModel::Diagnostics), 0);
        model.optionRequested(SettingsModel::Power, 0);
        QCOMPARE(model.choices().at(SettingsModel::Diagnostics), 2);
        controller.shutdown();
        model.monitoringRequested(true);
        model.refreshRequested();
        QCOMPARE(calls->load(), 3);
    }
};
QTEST_GUILESS_MAIN(PerformanceTest)
#include "PerformanceTest.moc"
