add_library(gcs_application STATIC VehicleStateStore.cpp Session.cpp FlightSession.cpp PerformancePolicy.cpp media/Lifecycle.cpp media/CapturePolicy.cpp)
target_sources(gcs_application PUBLIC FILE_SET HEADERS
    BASE_DIRS include FILES include/gcs/application/VehicleStateStore.h include/gcs/application/Session.h include/gcs/application/FlightSession.h include/gcs/application/PerformancePolicy.h
    include/gcs/application/media/Lifecycle.h include/gcs/application/media/CapturePolicy.h)
target_link_libraries(gcs_application PUBLIC gcs_contracts PRIVATE gcs_options)
