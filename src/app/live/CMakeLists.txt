add_library(gcs_live STATIC DiagnosticsController.cpp include/gcs/DiagnosticsController.h
    LibraryController.cpp include/gcs/LibraryController.h LiveController.cpp include/gcs/LiveController.h)
target_compile_definitions(gcs_live PRIVATE GCS_CONFIGURATION="$<CONFIG>")
target_sources(gcs_live PUBLIC FILE_SET HEADERS BASE_DIRS include FILES include/gcs/LiveController.h)
target_link_libraries(gcs_live PUBLIC gcs_diagnostics gcs_library gcs_video gcs_presentation gcs_video_surface
    PRIVATE gcs_gstreamer gcs_options Qt6::Concurrent)
check_project_links(gcs_live gcs_diagnostics gcs_library gcs_video gcs_presentation gcs_video_surface gcs_gstreamer gcs_options)
