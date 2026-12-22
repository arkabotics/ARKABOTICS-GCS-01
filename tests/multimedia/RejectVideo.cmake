foreach(path IN ITEMS "${CMAKE_CURRENT_BINARY_DIR}/absent.webm" "${CMAKE_CURRENT_LIST_FILE}")
    execute_process(
        COMMAND "${GCS}" --media-smoke-test --fullscreen --video-file "${path}"
        RESULT_VARIABLE result ERROR_VARIABLE diagnostic TIMEOUT 18
    )
    if(NOT "${result}" STREQUAL "1" OR (NOT WIN32 AND NOT diagnostic MATCHES "Media smoke failed:"))
        message(FATAL_ERROR "Expected a video error for ${path}, got ${result}: ${diagnostic}")
    endif()
endforeach()

# Use a separate empty plugin registry without changing the installed SDK.
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/empty-plugins")
set(ENV{GST_PLUGIN_SYSTEM_PATH_1_0} "${CMAKE_CURRENT_BINARY_DIR}/empty-plugins")
set(ENV{GST_PLUGIN_PATH_1_0} "${CMAKE_CURRENT_BINARY_DIR}/empty-plugins")
set(ENV{GST_REGISTRY_1_0} "${CMAKE_CURRENT_BINARY_DIR}/no-plugins.bin")
execute_process(
    COMMAND "${GCS}" --media-smoke-test --fullscreen
    RESULT_VARIABLE result ERROR_VARIABLE diagnostic TIMEOUT 18
)
if(NOT "${result}" STREQUAL "1" OR (NOT WIN32 AND NOT diagnostic MATCHES "Media smoke failed:"))
    message(FATAL_ERROR "Expected a missing plugin failure, got ${result}: ${diagnostic}")
endif()
