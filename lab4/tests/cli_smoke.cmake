execute_process(COMMAND "${APP}" INPUT_FILE "${INPUT}" RESULT_VARIABLE result OUTPUT_VARIABLE output TIMEOUT 5)
if(NOT result EQUAL 0 OR NOT output MATCHES "Commands:")
    message(FATAL_ERROR "CLI smoke test failed: ${result}")
endif()
