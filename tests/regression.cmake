execute_process(COMMAND "${PROGRAM}" --defaults --headless --data "${OUTPUT}" RESULT_VARIABLE result)
if(NOT result EQUAL 0)
  message(FATAL_ERROR "Simulator failed: ${result}")
endif()
# Compare all ten columns of all 10,001 samples. Text is identical on the tested GCC/Linux build.
# Other compilers may differ in floating-point formatting/rounding; physics_tests still tests numerical tolerances.
execute_process(COMMAND "${CMAKE_COMMAND}" -E compare_files "${OUTPUT}" "${REFERENCE}" RESULT_VARIABLE result)
if(NOT result EQUAL 0)
  message(FATAL_ERROR "Legacy trajectory differs byte-for-byte; inspect numerical values before concluding physics differs")
endif()
