add_library(gcs_services STATIC Simulation.cpp Recording.cpp)
target_sources(gcs_services PUBLIC FILE_SET HEADERS BASE_DIRS include FILES
    include/gcs/services/Simulation.h
    include/gcs/services/Recording.h
)
target_link_libraries(gcs_services PUBLIC gcs_contracts PRIVATE gcs_options)
