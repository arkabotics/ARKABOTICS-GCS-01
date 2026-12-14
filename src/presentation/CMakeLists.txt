qt_add_qml_module(gcs_presentation
    STATIC
    URI Arkabotics.Presentation
    SOURCES SessionModel.cpp Readouts.cpp include/gcs/presentation/SessionModel.h
)
target_sources(gcs_presentation PUBLIC FILE_SET HEADERS BASE_DIRS include FILES
    include/gcs/presentation/SessionModel.h)
# The generated registrar includes the exported header by its file name.
target_include_directories(gcs_presentation PRIVATE include/gcs/presentation)
target_link_libraries(gcs_presentation PUBLIC Qt6::Core Qt6::Qml gcs_contracts PRIVATE gcs_options)
