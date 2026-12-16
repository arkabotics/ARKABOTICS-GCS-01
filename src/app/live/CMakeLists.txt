add_library(gcs_live STATIC LiveController.cpp include/gcs/LiveController.h)
target_sources(gcs_live PUBLIC FILE_SET HEADERS BASE_DIRS include FILES include/gcs/LiveController.h)
target_link_libraries(gcs_live PUBLIC gcs_video gcs_presentation gcs_video_surface
    PRIVATE gcs_gstreamer gcs_options Qt6::Concurrent)
check_project_links(gcs_live gcs_video gcs_presentation gcs_video_surface gcs_gstreamer gcs_options)
