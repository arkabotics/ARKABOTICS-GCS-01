add_executable(bootstrap_test BootstrapTest.cpp)
target_link_libraries(bootstrap_test PRIVATE gcs_options gcs_bootstrap Qt6::Test)

add_executable(shell_test QuickTest.cpp)
target_link_libraries(shell_test PRIVATE gcs_options gcs_shellplugin Qt6::QuickTest Qt6::Quick)

add_test(NAME bootstrap.unit COMMAND bootstrap_test)
add_test(NAME shell.quick COMMAND shell_test -input "${CMAKE_CURRENT_SOURCE_DIR}/qml")
add_test(NAME app.smoke COMMAND gcs --smoke-test)
add_test(NAME app.fullscreen COMMAND gcs --fullscreen --profile efficiency --smoke-test)
add_test(NAME profile.cli COMMAND "${CMAKE_COMMAND}" "-DGCS=$<TARGET_FILE:gcs>"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/ProfileCli.cmake")
set_tests_properties(profile.cli PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software"
    TIMEOUT 60
)

set_tests_properties(bootstrap.unit shell.quick app.smoke app.fullscreen PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software"
    TIMEOUT 20
)

get_target_property(shell_files gcs_shell QT_QML_MODULE_QML_FILES)
add_custom_target(check-qml
    COMMAND Qt6::qmllint --max-warnings 0
        -I "${QT6_INSTALL_PREFIX}/${QT6_INSTALL_QML}"
        -I "${QT_QML_OUTPUT_DIRECTORY}"
        ${shell_files}
        "${CMAKE_CURRENT_SOURCE_DIR}/qml/tst_Shell.qml"
    DEPENDS gcs_shell
    VERBATIM
)

add_executable(source_test SourceTest.cpp)
target_link_libraries(source_test PRIVATE gcs_options gcs_services gcs_files Qt6::Test)
add_test(NAME sources.unit COMMAND source_test)
set_tests_properties(sources.unit PROPERTIES TIMEOUT 20)

add_executable(session_test SessionTest.cpp)
target_link_libraries(session_test PRIVATE gcs_options gcs_application gcs_services Qt6::Test)
add_test(NAME session.unit COMMAND session_test)
add_executable(flight_session_test FlightSessionTest.cpp)
target_link_libraries(flight_session_test PRIVATE gcs_options gcs_application Qt6::Test)
add_test(NAME flight.session COMMAND flight_session_test)
set_tests_properties(flight.session PROPERTIES TIMEOUT 20)

add_executable(integration_test IntegrationTest.cpp)
target_link_libraries(integration_test PRIVATE gcs_options gcs_bootstrap gcs_services gcs_files Qt6::Test)
add_test(NAME session.integration COMMAND integration_test)
add_test(NAME simulation.smoke COMMAND gcs --smoke-test --scenario normal --seed 42)
add_test(NAME recording.smoke COMMAND gcs --smoke-test --recording "${CMAKE_CURRENT_SOURCE_DIR}/fixtures/flight.csv")
add_test(NAME recording.corrupt COMMAND "${CMAKE_COMMAND}"
    "-DGCS=$<TARGET_FILE:gcs>" "-DCSV=${CMAKE_CURRENT_SOURCE_DIR}/fixtures/corrupt.csv"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/RejectCorrupt.cmake")

set_tests_properties(session.unit session.integration simulation.smoke recording.smoke recording.corrupt
    PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software" TIMEOUT 20)

add_executable(shell_ui_test ShellUiTest.cpp)
target_link_libraries(shell_ui_test PRIVATE gcs_options gcs_bootstrap gcs_services Qt6::Test)
add_test(NAME shell.integration COMMAND shell_ui_test)
add_test(NAME shell.scaled COMMAND shell_test -input "${CMAKE_CURRENT_SOURCE_DIR}/qml")
set_tests_properties(shell.integration shell.scaled PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software"
    TIMEOUT 30)
set_property(TEST shell.scaled APPEND PROPERTY ENVIRONMENT "QT_SCALE_FACTOR=1.5")

add_executable(performance_test PerformanceTest.cpp)
target_link_libraries(performance_test PRIVATE gcs_options gcs_bootstrap gcs_files Qt6::Test)
add_test(NAME performance.unit COMMAND performance_test)
set_tests_properties(performance.unit PROPERTIES TIMEOUT 30)

add_executable(settings_ui_test SettingsUiTest.cpp)
target_link_libraries(settings_ui_test PRIVATE gcs_options gcs_bootstrap gcs_services gcs_files Qt6::Test)
add_test(NAME settings.integration COMMAND settings_ui_test)
add_test(NAME settings.scaled COMMAND settings_ui_test)
set_tests_properties(settings.integration settings.scaled PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software"
    TIMEOUT 30)
set_property(TEST settings.scaled APPEND PROPERTY ENVIRONMENT "QT_SCALE_FACTOR=1.5")

add_executable(video_lifecycle_test multimedia/LifecycleTest.cpp)
target_link_libraries(video_lifecycle_test PRIVATE gcs_application gcs_options Qt6::Test)
add_test(NAME media.lifecycle COMMAND video_lifecycle_test)
set_tests_properties(media.lifecycle PROPERTIES TIMEOUT 20)
if(GCS_MEDIA_GSTREAMER)
    add_subdirectory(multimedia)
endif()

add_executable(workspace_test WorkspaceTest.cpp)
target_link_libraries(workspace_test PRIVATE gcs_options gcs_bootstrap gcs_services gcs_files Qt6::Test)
add_test(NAME workspace.integration COMMAND workspace_test)
set_tests_properties(workspace.integration PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software" TIMEOUT 30)

if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    add_test(NAME app.version COMMAND "${CMAKE_COMMAND}" "-DGCS=$<TARGET_FILE:gcs>"
        "-DEXPECTED=${GCS_RELEASE_VERSION}" -P "${CMAKE_CURRENT_SOURCE_DIR}/CheckVersion.cmake")
    set_tests_properties(app.version PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software" TIMEOUT 15)
endif()

foreach(size IN ITEMS 800x480 1024x600 1280x720 1920x1080)
    add_test(NAME desktop.preview.${size} COMMAND gcs --preview ${size} --smoke-test)
    set_tests_properties(desktop.preview.${size} PROPERTIES TIMEOUT 25
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software;QT_SCALE_FACTOR=0.75")
endforeach()
add_test(NAME desktop.window COMMAND gcs --desktop --smoke-test)
add_test(NAME desktop.portrait COMMAND gcs --preview 480x800 --smoke-test)
add_test(NAME desktop.conflict COMMAND gcs --preview 800x480 --fullscreen --smoke-test)
set_tests_properties(desktop.window desktop.portrait desktop.conflict PROPERTIES
    TIMEOUT 25 ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software")
set_tests_properties(desktop.portrait desktop.conflict PROPERTIES WILL_FAIL TRUE)

add_test(NAME map.backend-info COMMAND "${CMAKE_COMMAND}"
    "-DGCS=$<TARGET_FILE:gcs>" "-DMAP_ENABLED=${GCS_MAP_MAPLIBRE}"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/maps/CheckBackend.cmake")
set_tests_properties(map.backend-info PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 10)
if(GCS_MAP_MAPLIBRE)
    find_package(Qt6 6.8 REQUIRED COMPONENTS OpenGL)
    add_executable(map_renderer_test maps/RendererTest.cpp)
    target_link_libraries(map_renderer_test PRIVATE QMapLibre::Core Qt6::OpenGL Qt6::Test gcs_options)
    add_test(NAME map.native-render COMMAND map_renderer_test)
    set_tests_properties(map.native-render PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 15)
endif()

if(GCS_MAP_MAPLIBRE AND CMAKE_SYSTEM_NAME STREQUAL "Linux")
    find_package(Python3 REQUIRED COMPONENTS Interpreter)
    add_executable(map_workspace_test maps/WorkspaceRenderTest.cpp ../src/app/MapBackendInfo.cpp)
    set_target_properties(map_workspace_test PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
    target_compile_definitions(map_workspace_test PRIVATE GCS_MAP_MODULE="$<TARGET_FILE_NAME:gcs_map_native>")
    add_dependencies(map_workspace_test gcs_map_native)
    target_link_libraries(map_workspace_test PRIVATE gcs_bootstrap gcs_services Qt6::Test gcs_options)
    if(GCS_MEDIA_GSTREAMER)
        target_compile_definitions(map_workspace_test PRIVATE GCS_TEST_MAP_MEDIA)
        target_link_libraries(map_workspace_test PRIVATE gcs_live)
    endif()
    add_test(NAME map.workspace COMMAND "${Python3_EXECUTABLE}" -B
        "${CMAKE_CURRENT_SOURCE_DIR}/maps/workspace_test.py" "$<TARGET_FILE:map_workspace_test>")
    set_tests_properties(map.workspace PROPERTIES TIMEOUT 180 RUN_SERIAL TRUE SKIP_RETURN_CODE 77)
    add_test(NAME map.gestures-and-faults COMMAND "${Python3_EXECUTABLE}" -B
        "${CMAKE_CURRENT_SOURCE_DIR}/maps/workspace_test.py" "$<TARGET_FILE:map_workspace_test>" --map-only)
    set_tests_properties(map.gestures-and-faults PROPERTIES TIMEOUT 180 RUN_SERIAL TRUE SKIP_RETURN_CODE 77)
    add_test(NAME map.offline COMMAND "${Python3_EXECUTABLE}" -B
        "${CMAKE_CURRENT_SOURCE_DIR}/maps/offline_test.py" "$<TARGET_FILE:map_workspace_test>")
    set_tests_properties(map.offline PROPERTIES TIMEOUT 160 RUN_SERIAL TRUE SKIP_RETURN_CODE 77)
    add_test(NAME map.verification COMMAND "${Python3_EXECUTABLE}" -B
        "${CMAKE_CURRENT_SOURCE_DIR}/maps/verification_test.py" "$<TARGET_FILE:map_workspace_test>")
    set_tests_properties(map.verification PROPERTIES TIMEOUT 45 RUN_SERIAL TRUE SKIP_RETURN_CODE 77)
endif()

add_executable(vehicle_position_test VehiclePositionTest.cpp)
target_link_libraries(vehicle_position_test PRIVATE gcs_options gcs_bootstrap Qt6::Test)
add_test(NAME flight.position COMMAND vehicle_position_test)
set_tests_properties(flight.position PROPERTIES TIMEOUT 20)

add_executable(map_geo_test maps/GeoTest.cpp)
target_link_libraries(map_geo_test PRIVATE gcs_options gcs_application Qt6::Test)
add_test(NAME map.geo-unit COMMAND map_geo_test)
