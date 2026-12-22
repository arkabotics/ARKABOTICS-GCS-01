qt_add_qml_module(gcs_presentation
    STATIC
    URI Arkabotics.Presentation
    SOURCES HistoryModel.cpp EventModel.cpp InputMonitor.cpp SessionModel.cpp Readouts.cpp SettingsModel.cpp LiveModel.cpp LibraryModel.cpp DiagnosticsModel.cpp
        include/gcs/presentation/DiagnosticsModel.h
        include/gcs/presentation/LibraryModel.h
        include/gcs/presentation/HistoryModel.h include/gcs/presentation/InputMonitor.h
    include/gcs/presentation/EventModel.h
    include/gcs/presentation/LiveModel.h
        include/gcs/presentation/SessionModel.h include/gcs/presentation/SettingsModel.h
)
target_sources(gcs_presentation PUBLIC FILE_SET HEADERS BASE_DIRS include FILES
    include/gcs/presentation/SessionModel.h include/gcs/presentation/SettingsModel.h
    include/gcs/presentation/LibraryModel.h
    include/gcs/presentation/DiagnosticsModel.h
    include/gcs/presentation/HistoryModel.h include/gcs/presentation/InputMonitor.h
    include/gcs/presentation/EventModel.h
    include/gcs/presentation/LiveModel.h)
# The generated registrar includes the exported header by its file name.
target_include_directories(gcs_presentation PRIVATE include/gcs/presentation)
target_link_libraries(gcs_presentation PUBLIC Qt6::Core Qt6::Gui Qt6::Qml gcs_contracts PRIVATE gcs_options)
target_compile_definitions(gcs_presentation PRIVATE GCS_VERSION="${GCS_RELEASE_VERSION}")
