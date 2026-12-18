add_library(gcs_diagnostics STATIC Measurements.cpp Platform.cpp Report.cpp)
target_sources(gcs_diagnostics PUBLIC FILE_SET HEADERS BASE_DIRS include FILES
    include/gcs/diagnostics/Measurements.h include/gcs/diagnostics/Report.h
    include/gcs/diagnostics/Platform.h)
target_link_libraries(gcs_diagnostics PUBLIC Qt6::Core gcs_domain PRIVATE gcs_options)
check_project_links(gcs_diagnostics gcs_domain gcs_options)
