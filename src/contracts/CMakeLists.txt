add_library(gcs_contracts INTERFACE)
target_sources(gcs_contracts INTERFACE FILE_SET HEADERS
    BASE_DIRS include FILES include/gcs/contracts/MapPerformance.h include/gcs/contracts/RegionalMap.h include/gcs/contracts/Events.h include/gcs/contracts/Source.h include/gcs/contracts/Telemetry.h include/gcs/contracts/Recording.h
    include/gcs/contracts/Library.h include/gcs/contracts/Preferences.h include/gcs/contracts/VideoRecording.h)
target_link_libraries(gcs_contracts INTERFACE gcs_domain)
