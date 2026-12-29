void WorkspaceRenderTest::verification()
{
    const auto mode = qEnvironmentVariable("GCS_MAP_VERIFY");
    if (mode.isEmpty())
        QSKIP("Run through the MAP-07 fixture harness");

    PositionBridge bridge(flight::AircraftId{7});
    QVERIFY(bridge.listen(0));
    auto& session = bridge.model();
    MapBackend backend;
    QQmlApplicationEngine engine;
    auto* window =
        loadMainWindow(engine, "Map verification", &session, PerformanceProfile::Balanced);
    QVERIFY(window);
    window->setProperty("mapBackend", QVariant::fromValue(&backend));
    window->resize(800, 480);
    window->show();
    QVERIFY(QTest::qWaitForWindowExposed(window));
    window->setProperty("workspace", 1);
    auto surface = [&]() -> QQuickItem* {
        auto* page = window->findChild<QQuickItem*>("mapPage");
        return page ? page->property("surface").value<QQuickItem*>() : nullptr;
    };
    auto* track = window->findChild<HistoryModel*>("trackModel");
    QVERIFY(track);

    QUdpSocket sender;
    auto send = [&](int boot, int seq, int lat, int lon, int heading = 0, int fix = 2, int id = 7) {
        const auto bytes =
            QJsonDocument(QJsonObject{{"version", 1},
                                      {"source", "LIVE"},
                                      {"vehicle", id},
                                      {"boot", boot},
                                      {"seq", seq},
                                      {"utc_ms", QDateTime::currentMSecsSinceEpoch()},
                                      {"fix", fix},
                                      {"lat_e7", lat},
                                      {"lon_e7", lon},
                                      {"heading_cdeg", heading}})
                .toJson(QJsonDocument::Compact);
        QCOMPARE(sender.writeDatagram(bytes, QHostAddress::LocalHost, bridge.port()), bytes.size());
    };

    if (mode == "software") {
        QCOMPARE(window->rendererInterface()->graphicsApi(), QSGRendererInterface::Software);
        QVERIFY(!surface());
        send(3, 1, 0, 0, 35999);
        QVERIFY(QTest::qWaitFor([&] {
            auto* marker = window->findChild<QQuickItem*>("fallbackAircraft");
            return marker && marker->isVisible() && session.heading() == "000";
        }));
        return;
    }
    QVERIFY(QTest::qWaitFor(
        [&] { return surface() && surface()->property("hasBackground").toBool(); }, 10000));

    const auto checkMarker = [&](QPointF point) {
        return QTest::qWaitFor([&] {
            return track->geoMarker().isValid() && track->geoMarker().toPointF() == point &&
                   surface()->property("showMarker").toBool();
        });
    };
    QVERIFY(!surface()->property("showMarker").toBool());
    send(3, 1, 0, 0, 35999);
    QVERIFY(checkMarker({0, 0}));
    QCOMPARE(session.heading(), QStringLiteral("000"));
    send(3, 2, 850511288, 0); // Encodable latitude just beyond Web Mercator.
    QVERIFY(QTest::qWaitFor([&] { return !surface()->property("showMarker").toBool(); }));
    QCOMPARE(session.positionState(), QStringLiteral("VALID"));
    send(3, 3, 850511287, 0);
    QVERIFY(checkMarker({0, 85.0511287}));
    send(3, 4, 120120000, 1799995000, 100);
    QVERIFY(checkMarker({179.9995, 12.012}));
    QVERIFY(QMetaObject::invokeMethod(surface(), "center"));
    send(3, 5, 120120000, -1799995000, 35900);
    QVERIFY(checkMarker({-179.9995, 12.012}));
    const auto wrapped = surface()->property("marker").toPointF();
    QVERIFY(QLineF(wrapped, surface()->boundingRect().center()).length() < 12);
    QVERIFY(QTest::qWaitFor([&] { return !track->geoPaths().isEmpty(); }, 400));

    send(3, 6, 120120000, 770120000, 0, 1);
    QVERIFY(checkMarker({77.012, 12.012}));
    QCOMPARE(session.positionState(), QStringLiteral("DEGRADED"));
    send(3, 7, 0, 0, 0, 0);
    QVERIFY(QTest::qWaitFor([&] { return !surface()->property("showMarker").toBool(); }));
    send(3, 8, 910000000, 0);
    QVERIFY(QTest::qWaitFor(
        [&] { return session.snapshot().sample && session.snapshot().sample->sequence == 8; }));
    QVERIFY(!surface()->property("showMarker").toBool());
    send(3, 9, 0, 0, 0, 2, 8);
    send(3, 8, 0, 0);
    send(3, 7, 0, 0);
    QVERIFY(QTest::qWaitFor([&] { return session.snapshot().discardedResponses >= 3; }));
    QVERIFY(!surface()->property("showMarker").toBool());
    QVERIFY(QTest::qWaitFor([&] { return session.positionState() == "LOST"; }));
    send(4, 1, 0, 0);
    QVERIFY(checkMarker({0, 0}));
    QVERIFY(track->geoPaths().isEmpty());
    QVERIFY(QTest::qWaitFor([&] { return session.positionState() == "STALE"; }));
    QVERIFY(!surface()->property("showMarker").toBool());
}
