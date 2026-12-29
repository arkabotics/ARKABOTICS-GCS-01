add_library(gcs_bootstrap STATIC PositionBridge.cpp EventJournal.cpp include/gcs/EventJournal.h Bootstrap.cpp SessionRunner.cpp SettingsController.cpp WindowCapabilities.cpp
    include/gcs/SessionRunner.h include/gcs/SettingsController.h)
target_sources(gcs_bootstrap PUBLIC FILE_SET HEADERS
    BASE_DIRS include
    FILES include/gcs/PositionBridge.h include/gcs/EventJournal.h include/gcs/Bootstrap.h include/gcs/SessionRunner.h include/gcs/SettingsController.h
)
target_link_libraries(gcs_bootstrap PUBLIC Qt6::Quick Qt6::Network gcs_application gcs_presentation PRIVATE Qt6::Concurrent gcs_options gcs_shellplugin)

qt_add_executable(gcs main.cpp Desktop.cpp Desktop.h MapBackendInfo.cpp)
target_compile_definitions(gcs PRIVATE GCS_VERSION="${GCS_RELEASE_VERSION}")
option(GCS_QML_PROFILING "Enable the Qt QML debug connector for local development only" OFF)
if(GCS_QML_PROFILING)
    target_compile_definitions(gcs PRIVATE QT_QML_DEBUG)
endif()
target_link_libraries(gcs PRIVATE gcs_options gcs_bootstrap gcs_services gcs_files)
set_target_properties(gcs PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
    WIN32_EXECUTABLE TRUE
)
install(TARGETS gcs RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}")
if(GCS_MEDIA_GSTREAMER AND CMAKE_SYSTEM_NAME STREQUAL "Linux")
    install(FILES arkabotics-gcs.desktop DESTINATION "${CMAKE_INSTALL_DATADIR}/applications")
    install(FILES arkabotics-gcs.svg DESTINATION "${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps")
endif()
if(WIN32)
    target_sources(gcs PRIVATE arkabotics-gcs.rc)
    target_include_directories(gcs PRIVATE "$<$<COMPILE_LANGUAGE:RC>:${CMAKE_CURRENT_SOURCE_DIR}>")
endif()
