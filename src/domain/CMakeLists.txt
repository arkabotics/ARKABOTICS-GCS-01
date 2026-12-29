add_library(gcs_domain STATIC Models.cpp Performance.cpp media/Video.cpp media/Capture.cpp)
target_sources(gcs_domain PUBLIC FILE_SET HEADERS BASE_DIRS include FILES include/gcs/domain/GeoMath.h include/gcs/domain/Models.h include/gcs/domain/FlightSession.h include/gcs/domain/Performance.h
    include/gcs/domain/media/Video.h include/gcs/domain/media/SourcePolicy.h include/gcs/domain/media/Capture.h)
target_link_libraries(gcs_domain PRIVATE gcs_options)
