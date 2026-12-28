add_library(gcs_files STATIC EventStore.cpp LocalRecording.cpp Csv.cpp JsonSettings.cpp Hardware.cpp)
target_sources(gcs_files PUBLIC FILE_SET HEADERS BASE_DIRS include FILES
    include/gcs/infrastructure/LocalRecording.h
    include/gcs/infrastructure/EventStore.h include/gcs/infrastructure/Csv.h
    include/gcs/infrastructure/Preferences.h include/gcs/infrastructure/SettingsFile.h)
target_link_libraries(gcs_files PUBLIC gcs_contracts Qt6::Core PRIVATE gcs_options)

# Keep the base viewer usable on minimal Qt installations.
if(TARGET Qt6::Sql)
    target_link_libraries(gcs_files PRIVATE Qt6::Sql)
    target_compile_definitions(gcs_files PRIVATE GCS_EVENT_SQL)
endif()
