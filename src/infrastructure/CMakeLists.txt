add_library(gcs_files STATIC LocalRecording.cpp Csv.cpp JsonSettings.cpp Hardware.cpp)
target_sources(gcs_files PUBLIC FILE_SET HEADERS BASE_DIRS include FILES
    include/gcs/infrastructure/LocalRecording.h
    include/gcs/infrastructure/Csv.h
    include/gcs/infrastructure/Preferences.h)
target_link_libraries(gcs_files PUBLIC gcs_contracts Qt6::Core PRIVATE gcs_options)
