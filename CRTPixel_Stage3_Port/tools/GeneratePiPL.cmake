if(NOT DEFINED CL_EXE OR NOT DEFINED AE_HEADERS OR NOT DEFINED PIPL_TOOL OR NOT DEFINED INPUT_R OR NOT DEFINED OUTPUT_RR OR NOT DEFINED OUTPUT_RRC OR NOT DEFINED OUTPUT_RC)
  message(FATAL_ERROR "GeneratePiPL.cmake: missing required input variable")
endif()

execute_process(
  COMMAND "${CL_EXE}" /nologo "/I${AE_HEADERS}" /EP "${INPUT_R}"
  OUTPUT_FILE "${OUTPUT_RR}"
  ERROR_VARIABLE CL_ERROR
  RESULT_VARIABLE CL_RESULT
)
if(NOT CL_RESULT EQUAL 0)
  message(FATAL_ERROR "PiPL preprocessor failed (${CL_RESULT}): ${CL_ERROR}")
endif()

execute_process(
  COMMAND "${PIPL_TOOL}" "${OUTPUT_RR}" "${OUTPUT_RRC}"
  RESULT_VARIABLE PIPL_RESULT
  OUTPUT_VARIABLE PIPL_OUTPUT
  ERROR_VARIABLE PIPL_ERROR
)
if(NOT PIPL_RESULT EQUAL 0)
  message(FATAL_ERROR "PiPLtool failed (${PIPL_RESULT}): ${PIPL_OUTPUT} ${PIPL_ERROR}")
endif()

execute_process(
  COMMAND "${CL_EXE}" /nologo /D MSWindows /EP "${OUTPUT_RRC}"
  OUTPUT_FILE "${OUTPUT_RC}"
  ERROR_VARIABLE RC_ERROR
  RESULT_VARIABLE RC_RESULT
)
if(NOT RC_RESULT EQUAL 0)
  message(FATAL_ERROR "Windows PiPL resource preprocessing failed (${RC_RESULT}): ${RC_ERROR}")
endif()

if(NOT EXISTS "${OUTPUT_RC}" OR "${OUTPUT_RC}" STREQUAL "")
  message(FATAL_ERROR "PiPL resource compiler output was not created")
endif()
message(STATUS "Generated After Effects PiPL resource: ${OUTPUT_RC}")
