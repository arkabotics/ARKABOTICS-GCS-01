function(check_profile expected)
    execute_process(
        COMMAND "${GCS}" --smoke-test --scenario normal --seed 42 ${ARGN}
        RESULT_VARIABLE result ERROR_VARIABLE diagnostic TIMEOUT 18
    )
    if(NOT "${result}" STREQUAL "${expected}")
        message(FATAL_ERROR "Unexpected profile result for ${ARGN}: ${result} ${diagnostic}")
    endif()
    if(NOT WIN32 AND expected EQUAL 1 AND NOT diagnostic MATCHES "Select one profile")
        message(FATAL_ERROR "Missing profile validation diagnostic: ${diagnostic}")
    endif()
endfunction()

foreach(name auto efficiency embedded-efficiency balanced high-performance custom)
    check_profile(0 --profile "${name}")
endforeach()
check_profile(1 --profile unknown)
check_profile(1 --profile balanced --profile high-performance)
