execute_process(COMMAND "${GCS}" --version OUTPUT_VARIABLE version
    OUTPUT_STRIP_TRAILING_WHITESPACE RESULT_VARIABLE status TIMEOUT 10)
if(NOT "${status}" STREQUAL "0" OR NOT version STREQUAL "ARKABOTICS GCS-01 ${EXPECTED}")
    message(FATAL_ERROR "Unexpected application version '${version}' (exit ${status})")
endif()
