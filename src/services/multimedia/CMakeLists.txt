if(MSVC)
    # Use native import libraries. Unix pkg-config can return MinGW paths on Windows.
    file(TO_CMAKE_PATH "$ENV{GSTREAMER_1_0_ROOT_MSVC_X86_64}" gst_sdk)
    find_path(gst_include gst/gst.h PATHS "${gst_sdk}/include/gstreamer-1.0" NO_DEFAULT_PATH REQUIRED)
    add_library(PkgConfig::GSTREAMER INTERFACE IMPORTED GLOBAL)
    target_include_directories(PkgConfig::GSTREAMER INTERFACE "${gst_include}"
        "${gst_sdk}/include/glib-2.0" "${gst_sdk}/lib/glib-2.0/include")
    foreach(lib gstapp gstvideo gstbase gstreamer gobject glib)
        find_library(gst_${lib} NAMES ${lib}-1.0 ${lib}-2.0 PATHS "${gst_sdk}/lib" NO_DEFAULT_PATH REQUIRED)
        target_link_libraries(PkgConfig::GSTREAMER INTERFACE "${gst_${lib}}")
    endforeach()
else()
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(GSTREAMER REQUIRED IMPORTED_TARGET GLOBAL
        gstreamer-1.0>=1.22 gstreamer-app-1.0>=1.22 gstreamer-video-1.0>=1.22)
endif()

set(storage_source recording/LocalOutput.cpp)
if(WIN32)
    set(storage_source recording/WindowsOutput.cpp)
endif()

add_library(gcs_video STATIC sessions/Session.cpp include/gcs/media/Session.h
    recording/Attempt.cpp ${storage_source} recording/Recorder.cpp include/gcs/media/Recorder.h)
target_sources(gcs_video PUBLIC FILE_SET HEADERS BASE_DIRS include FILES
    include/gcs/media/Session.h include/gcs/media/Backend.h
    include/gcs/media/Recorder.h include/gcs/media/RecordingPorts.h)
target_link_libraries(gcs_video PUBLIC gcs_application Qt6::Gui PRIVATE gcs_options Qt6::Concurrent)
check_project_links(gcs_video gcs_application gcs_options)

add_library(gcs_gstreamer STATIC
    sources/LocalSource.cpp backends/gstreamer/Backend.cpp backends/gstreamer/Frame.cpp
    backends/gstreamer/Rtsp.cpp backends/gstreamer/Preview.cpp backends/gstreamer/Pipeline.cpp backends/gstreamer/WebmWriter.cpp
    backends/gstreamer/ValidateWebm.cpp)
target_sources(gcs_gstreamer PUBLIC FILE_SET HEADERS BASE_DIRS include FILES include/gcs/media/GStreamer.h)
target_include_directories(gcs_gstreamer PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(gcs_gstreamer PUBLIC gcs_video PRIVATE gcs_options PkgConfig::GSTREAMER)
check_project_links(gcs_gstreamer gcs_video gcs_options)

add_library(gcs_video_surface STATIC presentation/Surface.cpp include/gcs/media/Surface.h)
target_sources(gcs_video_surface PUBLIC FILE_SET HEADERS BASE_DIRS include FILES include/gcs/media/Surface.h)
target_link_libraries(gcs_video_surface PUBLIC Qt6::Quick PRIVATE gcs_options)
check_project_links(gcs_video_surface gcs_options)

add_executable(gcs_media_probe ../../app/media/main.cpp)
target_link_libraries(gcs_media_probe PRIVATE gcs_options gcs_gstreamer gcs_video_surface
    gcs_bootstrap gcs_files Qt6::Concurrent)
set_target_properties(gcs_media_probe PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
check_project_links(gcs_media_probe gcs_options gcs_gstreamer gcs_video_surface gcs_bootstrap gcs_files)
