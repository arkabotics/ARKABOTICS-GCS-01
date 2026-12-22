find_program(GCS_FFMPEG ffmpeg REQUIRED)
add_executable(diagnostics_test DiagnosticsTest.cpp)
target_link_libraries(diagnostics_test PRIVATE gcs_options gcs_diagnostics Qt6::Test)
add_test(NAME media.diagnostics COMMAND diagnostics_test)
set_tests_properties(media.diagnostics PROPERTIES TIMEOUT 20)
add_executable(video_test VideoTest.cpp)
target_link_libraries(video_test PRIVATE gcs_options gcs_gstreamer gcs_video_surface Qt6::Test)

add_test(NAME media.webm.fixture COMMAND "${GCS_FFMPEG}" -nostdin -v error -y -f lavfi
    -i testsrc2=size=320x180:rate=24:duration=1 -an -c:v libvpx -deadline realtime
    -threads 2 -b:v 500k fixture.webm)
add_test(NAME media.mp4.fixture COMMAND "${GCS_FFMPEG}" -nostdin -v error -y -f lavfi
    -i testsrc2=size=640x360:rate=30:duration=1 -an -c:v libx264 -threads 2
    -profile:v baseline -pix_fmt yuv420p -movflags +faststart fixture.mp4)
set_tests_properties(media.webm.fixture media.mp4.fixture PROPERTIES FIXTURES_SETUP clips TIMEOUT 20)
add_test(NAME media.integration COMMAND video_test)
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    add_executable(library_test LibraryTest.cpp)
    target_link_libraries(library_test PRIVATE gcs_options gcs_library gcs_gstreamer Qt6::Test)
    add_test(NAME media.library COMMAND library_test)
    set_tests_properties(media.library PROPERTIES FIXTURES_REQUIRED clips TIMEOUT 90)
    add_executable(live_ui_test LiveUiTest.cpp)
    target_link_libraries(live_ui_test PRIVATE gcs_options gcs_bootstrap gcs_live Qt6::Test)
    add_test(NAME media.live_ui COMMAND live_ui_test)
    set_tests_properties(media.live_ui PROPERTIES TIMEOUT 75
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software;XDG_CONFIG_HOME=${CMAKE_CURRENT_BINARY_DIR}/config")
    add_test(NAME media.live_ui_scaled COMMAND live_ui_test)
    set_tests_properties(media.live_ui media.live_ui_scaled PROPERTIES FIXTURES_REQUIRED clips)
    set_tests_properties(media.live_ui_scaled PROPERTIES TIMEOUT 45
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software;QT_SCALE_FACTOR=1.5")
    add_executable(recording_test RecordingTest.cpp)
    target_link_libraries(recording_test PRIVATE gcs_options gcs_gstreamer Qt6::Test)
    add_test(NAME media.recording COMMAND recording_test)
    set_tests_properties(media.recording PROPERTIES TIMEOUT 90)
    # Keep parallel CTest jobs from starving real-time-paced recording checks.
    # The writer must still fail explicitly when a queue or deadline is exceeded.
    set_tests_properties(media.live_ui media.live_ui_scaled media.recording PROPERTIES RUN_SERIAL TRUE)
endif()
set_tests_properties(media.integration PROPERTIES FIXTURES_REQUIRED clips)
add_test(NAME media.live COMMAND gcs_media_probe --duration-ms 500)
add_test(NAME media.startup COMMAND gcs --fullscreen --profile efficiency --media-smoke-test
    --video-file "${CMAKE_CURRENT_BINARY_DIR}/fixture.webm")
set_tests_properties(media.startup PROPERTIES FIXTURES_REQUIRED clips)
add_test(NAME media.startup_errors COMMAND "${CMAKE_COMMAND}" "-DGCS=$<TARGET_FILE:gcs>"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/RejectVideo.cmake")
set_tests_properties(media.startup media.startup_errors PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software;XDG_CONFIG_HOME=${CMAKE_CURRENT_BINARY_DIR}/config;XDG_DATA_HOME=${CMAKE_CURRENT_BINARY_DIR}/data"
    TIMEOUT 60)
add_test(NAME media.fullscreen COMMAND gcs_media_probe --fullscreen --duration-ms 500)
add_test(NAME media.inventory COMMAND gcs_media_probe --capabilities)
set_tests_properties(media.integration media.live media.fullscreen media.inventory PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software;XDG_CONFIG_HOME=${CMAKE_CURRENT_BINARY_DIR}/config"
    TIMEOUT 60)

# Only the adapter test exercises native buffer layout and lease behavior.
add_executable(video_frame_test FrameTest.cpp)
target_include_directories(video_frame_test PRIVATE ../../src/services/multimedia/backends/gstreamer)
target_link_libraries(video_frame_test PRIVATE gcs_options gcs_gstreamer PkgConfig::GSTREAMER Qt6::Test)
add_test(NAME media.frame COMMAND video_frame_test)
set_tests_properties(media.frame PROPERTIES TIMEOUT 20)

if(WIN32)
    # Exercise the same LiveController, recording worker and library as the packaged app.
    add_executable(windows_live_ui_test LiveUiTest.cpp)
    target_link_libraries(windows_live_ui_test PRIVATE gcs_options gcs_bootstrap gcs_live Qt6::Test)
    add_test(NAME media.windows_record COMMAND windows_live_ui_test localPlayback)
    set_tests_properties(media.windows_record PROPERTIES RUN_SERIAL TRUE TIMEOUT 60
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software")
endif()

if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    find_package(Python3 REQUIRED COMPONENTS Interpreter)
    add_test(NAME media.rtsp COMMAND "${Python3_EXECUTABLE}" -B
        "${CMAKE_CURRENT_SOURCE_DIR}/rtsp_test.py" "$<TARGET_FILE:gcs>" "$<TARGET_FILE:gcs_media_probe>")
    set_tests_properties(media.rtsp PROPERTIES TIMEOUT 100 RUN_SERIAL TRUE
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software")
endif()
