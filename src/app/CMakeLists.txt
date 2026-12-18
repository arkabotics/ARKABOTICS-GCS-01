add_library(gcs_bootstrap STATIC EventJournal.cpp include/gcs/EventJournal.h Bootstrap.cpp SessionRunner.cpp SettingsController.cpp WindowCapabilities.cpp
    include/gcs/SessionRunner.h include/gcs/SettingsController.h)
target_sources(gcs_bootstrap PUBLIC FILE_SET HEADERS
    BASE_DIRS include
    FILES include/gcs/EventJournal.h include/gcs/Bootstrap.h include/gcs/SessionRunner.h include/gcs/SettingsController.h
)
target_link_libraries(gcs_bootstrap PUBLIC Qt6::Quick gcs_application gcs_presentation PRIVATE Qt6::Concurrent gcs_options gcs_shellplugin)

qt_add_executable(gcs main.cpp)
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
