execute_process(
    COMMAND "${GCS}" --smoke-test --recording "${CSV}"
    RESULT_VARIABLE result ERROR_VARIABLE diagnostic
    TIMEOUT 18
)
if(NOT result STREQUAL "1")
    message(FATAL_ERROR "Expected a recording failure, got ${result}: ${diagnostic}")
endif()
if(NOT WIN32 AND NOT diagnostic MATCHES "Invalid or non-increasing time line 4")
    message(FATAL_ERROR "Missing line-specific recording error: ${diagnostic}")
endif()
