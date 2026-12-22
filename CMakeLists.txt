cmake_minimum_required(VERSION 3.25)
project(ArkaboticsGCS VERSION 0.15.1 LANGUAGES CXX)
set(GCS_RELEASE_VERSION "${PROJECT_VERSION}-research.1")

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_BINARY_DIR)
    message(FATAL_ERROR "Use an out-of-source build, for example cmake --preset debug")
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(CTest)
include(cmake/ProjectOptions.cmake)

add_subdirectory(src/domain)
add_subdirectory(src/contracts)
add_subdirectory(src/application)
add_subdirectory(src/services)

# Keep the direction of direct, first-party links explicit. Qt supplies its own
# generated resource and plugin targets in addition to these project targets.
function(check_project_links target)
    get_target_property(links ${target} LINK_LIBRARIES)
    get_target_property(exports ${target} INTERFACE_LINK_LIBRARIES)
    list(APPEND links ${exports})
    foreach(link IN LISTS links)
        if(link MATCHES "^${target}_resources_[0-9]+$")
            continue()
        endif()
        if(link MATCHES "^gcs($|_)" AND NOT link IN_LIST ARGN)
            message(FATAL_ERROR "Unexpected project dependency: ${target} -> ${link}")
        endif()
    endforeach()
endfunction()

check_project_links(gcs_domain gcs_options)
check_project_links(gcs_application gcs_options gcs_contracts)
check_project_links(gcs_services gcs_options gcs_contracts)
check_project_links(gcs_contracts gcs_domain)

option(GCS_CORE_ONLY "Build the Qt-free libraries without a desktop kit" OFF)
option(GCS_MEDIA_GSTREAMER "Enable Live View and the local GStreamer engineering harness" OFF)
if(GCS_CORE_ONLY)
    if(GCS_MEDIA_GSTREAMER)
        message(FATAL_ERROR "The multimedia harness needs Qt Quick. Disable GCS_CORE_ONLY.")
    endif()
    if(BUILD_TESTING)
        message(FATAL_ERROR "The test harness requires Qt. Use -DBUILD_TESTING=OFF for core-only builds.")
    endif()
    return()
endif()

find_package(Qt6 6.8 REQUIRED COMPONENTS Quick Concurrent OPTIONAL_COMPONENTS Sql)
qt_standard_project_setup(REQUIRES 6.8)
set(QT_QML_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/qml")

add_subdirectory(src/infrastructure)
add_subdirectory(src/presentation)
add_subdirectory(src/shell)
add_subdirectory(src/app)

if(GCS_MEDIA_GSTREAMER)
    add_subdirectory(src/services/multimedia)
    add_subdirectory(src/services/media_library)
    add_subdirectory(src/services/diagnostics)
    add_subdirectory(src/app/live)
    target_compile_definitions(gcs PRIVATE GCS_LIVE_VIEW)
    target_link_libraries(gcs PRIVATE gcs_live)
endif()

if(BUILD_TESTING)
    find_package(Qt6 6.8 REQUIRED COMPONENTS Test QuickTest)
    add_subdirectory(tests)
    if(GCS_MEDIA_GSTREAMER AND CMAKE_SYSTEM_NAME STREQUAL "Linux")
        add_subdirectory(benchmarks EXCLUDE_FROM_ALL)
    endif()
endif()

check_project_links(gcs_files gcs_contracts gcs_options)
check_project_links(gcs_presentation gcs_contracts gcs_options)
check_project_links(gcs_shell gcs_presentationplugin)
check_project_links(gcs_bootstrap gcs_options gcs_shellplugin gcs_application gcs_presentation)
check_project_links(gcs gcs_options gcs_bootstrap gcs_services gcs_files gcs_live)

# Ship only the standard, dynamically linked Linux media build. Staging the
# telemetry-only desktop builds remains independent of this package.
if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND GCS_MEDIA_GSTREAMER AND
   CMAKE_BUILD_TYPE STREQUAL "Release" AND NOT GCS_QML_PROFILING AND
   NOT GCS_ENABLE_ASAN AND NOT GCS_ENABLE_UBSAN)
    install(FILES docs/release/README.md docs/release/THIRD_PARTY.md
            DESTINATION "${CMAKE_INSTALL_DATADIR}/doc/arkabotics-gcs")
    install(DIRECTORY docs/release/licenses DESTINATION "${CMAKE_INSTALL_DATADIR}/doc/arkabotics-gcs")
    set(CPACK_GENERATOR TGZ)
    set(CPACK_PACKAGE_NAME "arkabotics-gcs")
    set(CPACK_PACKAGE_VERSION "${GCS_RELEASE_VERSION}")
    set(CPACK_PACKAGE_FILE_NAME "${CPACK_PACKAGE_NAME}-${CPACK_PACKAGE_VERSION}-linux-${CMAKE_SYSTEM_PROCESSOR}")
    set(CPACK_STRIP_FILES ON)
    set(CPACK_PACKAGE_CHECKSUM SHA256)
    include(CPack)
endif()
