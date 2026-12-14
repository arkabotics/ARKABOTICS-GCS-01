add_library(gcs_contracts INTERFACE)
target_sources(gcs_contracts INTERFACE FILE_SET HEADERS
    BASE_DIRS include FILES include/gcs/contracts/Source.h include/gcs/contracts/Recording.h)
target_link_libraries(gcs_contracts INTERFACE gcs_domain)
