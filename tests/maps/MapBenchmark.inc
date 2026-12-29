// Invoked explicitly by benchmarks/scripts/map-performance.py.
void WorkspaceRenderTest::benchmark()
{
#ifndef GCS_TEST_MAP_MEDIA
    QSKIP("Build the multimedia benchmark configuration");
#else
    using namespace std::chrono;
    const auto workload = qEnvironmentVariable("GCS_MAP_WORKLOAD");
    if (workload.isEmpty())
        QSKIP("Select a benchmark workload");
    const bool soak = workload == "soak";
    const bool withMap = workload != "baseline";
    const bool telemetry = workload != "map" && workload != "offline";
    const bool media =
        workload == "baseline" || workload == "video" || workload == "record" || soak;
    const bool record = workload == "baseline" || workload == "record" || soak;
    const auto profile =
        profileFromKey(qEnvironmentVariable("GCS_MAP_PROFILE", "balanced").toStdString());
    QVERIFY(profile);
    SettingsModel settings;
    SettingsView config;
    config.active = *profile;
    config.effective = configuration({*profile, {}}, {});
    settings.publish(config);
    PositionBridge bridge(flight::AircraftId{7});
    QVERIFY(bridge.listen(0));
    QUdpSocket sender;
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    LiveController video(
        {video::TestPattern{}, dir.filePath("clips"), true, dir.filePath("catalog")});
    MapBackend backend;
    QQmlApplicationEngine engine;
    auto* window = loadMainWindow(engine, "Map benchmark", &bridge.model(), *profile, &settings,
                                  media ? &video.model() : nullptr);
    QVERIFY(window);
    if (withMap)
        window->setProperty("mapBackend", QVariant::fromValue(&backend));
    window->resize(800, 480);
    window->show();
    QVERIFY(QTest::qWaitForWindowExposed(window));
    if (media) {
        QVERIFY(video.attach(*window));
        QVERIFY(QTest::qWaitFor([&] { return video.hasVideoTexture(); }));
        if (record) {
            video.model().startRequested();
            QVERIFY(QTest::qWaitFor([&] { return video.model().recording(); }));
        }
    }

    if (soak) {
        video.configure(Sampling::OneSecond);
        video.model().diagnostics()->toggleRequested();
        QVERIFY(video.model().diagnostics()->active());
    }

    QElapsedTimer clock;
    clock.start();
    QObject observers;
    QList<double> swaps, gaps, canonical, overlay, overlaySwap;
    std::array<qint64, 512> sentAt{};
    qint64 pendingSwap = 0;
    qint64 lastSwap = -1;
    QObject::connect(
        window, &QQuickWindow::frameSwapped, &observers,
        [&] {
            const auto ns = clock.nsecsElapsed();
            if (lastSwap >= 0)
                swaps.append(double(ns - lastSwap) / 1e6);
            lastSwap = ns;
            if (pendingSwap && ns >= pendingSwap) {
                overlaySwap.append(double(ns - pendingSwap) / 1e6);
                pendingSwap = 0;
            }
        },
        Qt::QueuedConnection);
    QTimer gui, feed, navigation, visits;
    gui.setTimerType(Qt::PreciseTimer);
    qint64 lastTick = clock.nsecsElapsed();
    connect(&gui, &QTimer::timeout, this, [&] {
        const auto ns = clock.nsecsElapsed();
        gaps.append(double(ns - lastTick) / 1e6);
        lastTick = ns;
    });
    gui.start(16);
    qint64 sequence = 0;
    const auto latency = [](const Snapshot& snap) {
        const auto age = snap.age();
        return age ? double(age->count()) : -1.;
    };
    QHash<qint64, qint64> sent;
    connect(&bridge.model(), &SessionModel::snapshotChanged, &observers, [&] {
        const auto& snap = bridge.model().snapshot();
        if (snap.sample && sent.contains(qint64(snap.sample->sequence)))
            canonical.append(
                double(clock.nsecsElapsed() - sent.take(qint64(snap.sample->sequence))) / 1e6);
    });
    QPointer<QQuickItem> surface;
    QPointer<HistoryModel> track;
    qint64 shown = 0;
    connect(&feed, &QTimer::timeout, this, [&] {
        // Match the position encoded by the sender to the visual model before timing.
        if (track && track->geoMarker().isValid()) {
            const auto seq = qRound64((track->geoMarker().toPointF().x() - 77.012) * 1e7);
            if (seq > shown && bridge.model().snapshot().sample) {
                overlay.append(latency(bridge.model().snapshot()) +
                               double(seq < sequence ? sequence - seq : 0) * 50.);
                shown = seq;
            }
        }
        ++sequence;
        sent.remove(sequence - 512);
        sent.insert(sequence, clock.nsecsElapsed());
        sentAt[static_cast<std::size_t>(sequence) % sentAt.size()] = clock.nsecsElapsed();
        const auto utc =
            duration_cast<milliseconds>(system_clock::now().time_since_epoch()).count();
        const auto bytes =
            QByteArray("{\"version\":1,\"source\":\"LIVE\",\"vehicle\":7,\"boot\":1,\"seq\":") +
            QByteArray::number(sequence) + ",\"utc_ms\":" + QByteArray::number(utc) +
            ",\"fix\":2,\"lat_e7\":120120000,\"lon_e7\":" +
            QByteArray::number(770120000 + sequence) + "}";
        sender.writeDatagram(bytes, QHostAddress::LocalHost, bridge.port());
    });
    if (telemetry)
        feed.start(50);
    qint64 load = -1;
    if (withMap) {
        window->setProperty("workspace", 1);
        QVERIFY(QTest::qWaitFor(
            [&] {
                auto* page = window->findChild<QQuickItem*>("mapPage");
                surface = page ? page->property("surface").value<QQuickItem*>() : nullptr;
                return surface && surface->property("hasBackground").toBool();
            },
            15000));
        load = clock.elapsed();
        track = window->findChild<HistoryModel*>("trackModel");
        QVERIFY(track);
        connect(track.data(), &HistoryModel::changed, &observers, [&] {
            if (!track->geoMarker().isValid())
                return;
            const auto seq = qRound64((track->geoMarker().toPointF().x() - 77.012) * 1e7);
            if (seq > 0 && seq <= sequence)
                pendingSwap = sentAt[static_cast<std::size_t>(seq) % sentAt.size()];
        });
    }
    int visitCount = 0;
    if (soak) {
        connect(&visits, &QTimer::timeout, this, [&] {
            ++visitCount;
            window->setProperty("workspace", window->property("workspace").toInt() == 1 ? 0 : 1);
        });
        visits.start(5000);
    }
    if (workload == "navigation" || soak) {
        connect(&navigation, &QTimer::timeout, this, [&] {
            if (soak) {
                auto* page = window->findChild<QQuickItem*>("mapPage");
                surface = page ? page->property("surface").value<QQuickItem*>() : nullptr;
                track = window->findChild<HistoryModel*>("trackModel");
            }
            if (!surface)
                return;
            QMetaObject::invokeMethod(surface.data(), "gesture", Q_ARG(QPointF, QPointF(3, 1)),
                                      Q_ARG(double, 1.), Q_ARG(double, 0.),
                                      Q_ARG(QPointF, QPointF(400, 240)));
        });
        navigation.start(soak ? 100 : 25);
    }
    const auto first = video.state();
    const int seconds = qEnvironmentVariableIntValue("GCS_MAP_BENCH_SECONDS");
    QTest::qWait(seconds > 0 ? std::clamp(seconds, 1, 300) * 1000 : 6000);
    const auto last = video.state();
    feed.stop();
    gui.stop();
    navigation.stop();
    visits.stop();
    const auto percentile = [](QList<double> values, double p) {
        if (values.isEmpty())
            return -1.;
        std::sort(values.begin(), values.end());
        return values.at(qsizetype(double(values.size() - 1) * p));
    };
    QJsonObject report{
        {"load_ms", load},
        {"swaps", swaps.size()},
        {"swap_p50_ms", percentile(swaps, .5)},
        {"swap_p95_ms", percentile(swaps, .95)},
        {"gui_p99_ms", percentile(gaps, .99)},
        {"canonical_p95_ms", percentile(canonical, .95)},
        {"overlay_poll_p95_ms", percentile(overlay, .95)},
        {"overlay_next_swap_p95_ms", percentile(overlaySwap, .95)},
        {"delivered", qint64(last.delivered - first.delivered)},
        {"replaced", qint64(last.replaced - first.replaced)},
        {"received", qint64(last.received - first.received)},
        {"video_first_frame_ms",
         qint64(last.firstFrame ? duration_cast<milliseconds>(*last.firstFrame).count() : -1)},
        {"video_longest_gap_ms", qint64(duration_cast<milliseconds>(last.longestGap).count())},
        {"map_diagnostics",
         surface ? QJsonObject::fromVariantMap(surface->property("diagnostics").toMap())
                 : QJsonObject{}}};
    if (soak) {
        report.insert("workspace_switches", visitCount);
        report.insert("diagnostic_points", video.model().diagnostics()->reading()["count"].toInt());
        report.insert("canonical_samples", canonical.size());
        QVERIFY(video.model().running());
        QVERIFY(report.value("diagnostic_points").toInt() > 0);
    }
    if (record) {
        if (video.model().recording())
            video.model().stopRequested();
        QVERIFY(QTest::qWaitFor([&] { return !video.model().busy(); }, 15000));
        const auto capture = video.recordingState();
        report.insert("capture_phase", QString::fromLatin1(video::name(capture.phase)));
        report.insert("capture_error", QString::fromLatin1(video::name(capture.error)));
        report.insert("capture_frames", qint64(capture.artifact.frames));
    }
    qInfo().noquote() << "MAP06" << QJsonDocument(report).toJson(QJsonDocument::Compact);
    if (media) {
        video.shutdown();
        QVERIFY(QTest::qWaitFor([&] { return !video.pending(); }));
    }
#endif
}
