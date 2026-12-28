set(shell_qml
    Main.qml
    Theme.qml
    Symbols.qml
    Glyph.qml
    TouchButton.qml
    StatusIndicator.qml
    StatusBar.qml
    NoticeBar.qml
    NavigationBar.qml
    InstrumentPanel.qml
    MetricCard.qml
    ShellDialog.qml
    Overview.qml
    LiveView.qml
    LiveMenu.qml
    StreamDialog.qml
    EngineeringPage.qml
    DiagnosticTrend.qml
    DiagnosticTable.qml
    VideoHeader.qml
    VideoFooter.qml
    VideoButton.qml
    RecordButton.qml
    CaptureStrip.qml
    ClipLibrary.qml
    LibraryActions.qml
    LibraryTile.qml
    PlaybackSeek.qml
    IncompleteWorkspace.qml
    WorkspaceTitle.qml
    ReadingList.qml
    HealthPage.qml
    InputPage.qml
    NativeMapOverlay.qml
    MapPage.qml
    TrainingMap.qml
    LogsPage.qml
    PerformancePage.qml
    ProfileList.qml
    DevicePanel.qml
    PerformanceOptions.qml
)
qt_add_qml_module(gcs_shell
    STATIC
    URI Arkabotics.Shell
    CLASS_NAME GcsShellPlugin
    QML_FILES ${shell_qml}
    RESOURCES assets/AlpineLake.png
)
target_link_libraries(gcs_shell PRIVATE Qt6::Quick gcs_presentationplugin)
