add_library(gcs_domain STATIC Models.cpp)
target_sources(gcs_domain PUBLIC FILE_SET HEADERS BASE_DIRS include FILES include/gcs/domain/Models.h)
target_link_libraries(gcs_domain PRIVATE gcs_options)
