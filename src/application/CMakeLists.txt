add_library(gcs_application STATIC Session.cpp)
target_sources(gcs_application PUBLIC FILE_SET HEADERS
    BASE_DIRS include FILES include/gcs/application/Session.h)
target_link_libraries(gcs_application PUBLIC gcs_contracts PRIVATE gcs_options)
