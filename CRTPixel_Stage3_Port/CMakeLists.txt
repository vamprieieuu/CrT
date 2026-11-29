cmake_minimum_required(VERSION 3.20)
project(CRTPixelPort LANGUAGES CXX)
add_library(crtpixel_core STATIC src/core.cpp src/structures.cpp src/display.cpp src/signal.cpp src/overlays.cpp src/effects_common.cpp src/pipeline.cpp src/dispatcher.cpp src/effects/classic.cpp src/effects/phosphor.cpp src/effects/colorbloom.cpp src/effects/interference.cpp src/effects/extreme.cpp src/effects/chroma.cpp src/effects/neon.cpp src/effects/scatter.cpp src/effects/streak.cpp src/effects/contour.cpp src/effects/matrix.cpp src/effects/rgbbloom.cpp src/effects/reference.cpp src/effects/bloom_family.cpp src/effects/dither_family.cpp)
target_include_directories(crtpixel_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_features(crtpixel_core PUBLIC cxx_std_17)
if(MSVC)
  target_compile_options(crtpixel_core PRIVATE /W4 /permissive- /fp:precise)
else()
  target_compile_options(crtpixel_core PRIVATE -Wall -Wextra -Wpedantic -ffp-contract=off)
endif()
add_executable(crtpixel_core_tests tests/core_tests.cpp)
target_link_libraries(crtpixel_core_tests PRIVATE crtpixel_core)
add_executable(crtpixel_ae_ui_catalog_tests tests/ae_ui_catalog_tests.cpp)
target_include_directories(crtpixel_ae_ui_catalog_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src/ae)
if(MSVC)
  target_compile_options(crtpixel_core_tests PRIVATE /UNDEBUG)
  target_compile_options(crtpixel_ae_ui_catalog_tests PRIVATE /UNDEBUG)
else()
  target_compile_options(crtpixel_core_tests PRIVATE -UNDEBUG)
  target_compile_options(crtpixel_ae_ui_catalog_tests PRIVATE -UNDEBUG)
endif()
enable_testing()
add_test(NAME crtpixel_core_tests COMMAND crtpixel_core_tests)
add_test(NAME crtpixel_ae_ui_catalog_tests COMMAND crtpixel_ae_ui_catalog_tests)

find_program(NODE_EXECUTABLE node)
if(NODE_EXECUTABLE)
  add_test(NAME effect_catalog_validation COMMAND ${NODE_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/validate_catalog.js ${CMAKE_CURRENT_SOURCE_DIR}/catalog/effects.catalog.json)
  add_test(NAME js_golden_fixture_validation COMMAND ${NODE_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/validate_js_golden.js ${CMAKE_CURRENT_SOURCE_DIR}/tests/golden_js)
  add_test(NAME ae_ui_asset_catalog_validation COMMAND ${NODE_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/validate_ae_ui.js)
  add_test(NAME ae_adapter_structure_validation COMMAND ${NODE_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/validate_ae_adapter.js)
  add_test(NAME ae_render_contract_validation COMMAND ${NODE_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/validate_ae_render_contract.js)
endif()

# Optional source-vs-native comparator. Generate tests/generated_source_defaults.hpp
# from the original JS source with tools/generate_cpp_defaults.js before building.
if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/tests/generated_source_defaults.hpp)
  add_executable(crtpixel_golden_compare tools/compare_js_golden.cpp)
  target_link_libraries(crtpixel_golden_compare PRIVATE crtpixel_core)
  target_include_directories(crtpixel_golden_compare PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/tests)
  add_test(NAME js_cpp_golden_comparison COMMAND crtpixel_golden_compare ${CMAKE_CURRENT_SOURCE_DIR}/tests/golden_js ${CMAKE_CURRENT_BINARY_DIR}/js_cpp_parity.csv)
endif()


# Native After Effects plug-in (Windows x64). The host adapter is optional on
# non-Windows builders; the portable core and its tests remain cross-platform.
if(WIN32)
  set(CRTPX_AE_SDK_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/extern/AfterEffectsSDK/Examples" CACHE PATH "After Effects SDK Examples root")
  if(EXISTS "${CRTPX_AE_SDK_ROOT}/Headers/AE_Effect.h" AND EXISTS "${CRTPX_AE_SDK_ROOT}/Resources/PiPLtool.exe")
    set(CRTPX_PIPL_R "${CMAKE_CURRENT_SOURCE_DIR}/src/ae/CRTPixel_PiPL.r")
    set(CRTPX_PIPL_RR "${CMAKE_CURRENT_BINARY_DIR}/CRTPixel_PiPL.rr")
    set(CRTPX_PIPL_RRC "${CMAKE_CURRENT_BINARY_DIR}/CRTPixel_PiPL.rrc")
    set(CRTPX_PIPL_RC "${CMAKE_CURRENT_BINARY_DIR}/CRTPixel_PiPL.rc")
    set(CRTPX_PIPL_SCRIPT "${CMAKE_CURRENT_SOURCE_DIR}/tools/generate_pipl.ps1")
    add_custom_command(OUTPUT "${CRTPX_PIPL_RC}"
      COMMAND powershell -NoProfile -ExecutionPolicy Bypass -File "${CRTPX_PIPL_SCRIPT}"
        -Compiler "${CMAKE_CXX_COMPILER}"
        -SdkHeaders "${CRTPX_AE_SDK_ROOT}/Headers"
        -PiPLTool "${CRTPX_AE_SDK_ROOT}/Resources/PiPLtool.exe"
        -InputR "${CRTPX_PIPL_R}"
        -OutputRc "${CRTPX_PIPL_RC}"
      DEPENDS "${CRTPX_PIPL_R}" "${CRTPX_PIPL_SCRIPT}" VERBATIM)
    set_source_files_properties("${CRTPX_PIPL_RC}" PROPERTIES GENERATED TRUE)
    add_library(crtpixel_ae SHARED src/ae/CRTPixelAE.cpp src/ae/AEFX_SuiteHelper.cpp src/ae/CrT.def "${CRTPX_AE_SDK_ROOT}/Util/AEGP_SuiteHandler.cpp" "${CRTPX_PIPL_RC}")
    target_include_directories(crtpixel_ae PRIVATE
      "${CRTPX_AE_SDK_ROOT}/Headers" "${CRTPX_AE_SDK_ROOT}/Headers/SP"
      "${CRTPX_AE_SDK_ROOT}/Headers/Win" "${CRTPX_AE_SDK_ROOT}/Util"
      "${CMAKE_CURRENT_SOURCE_DIR}/tests" "${CMAKE_CURRENT_SOURCE_DIR}/include")
    target_compile_features(crtpixel_ae PRIVATE cxx_std_17)
    target_compile_definitions(crtpixel_ae PRIVATE AE_OS_WIN=1 AE_PROC_INTELx64=1)
    target_compile_options(crtpixel_ae PRIVATE /W4 /EHsc /permissive- /fp:precise)
    target_link_libraries(crtpixel_ae PRIVATE crtpixel_core comdlg32)
    if(MSVC)
      target_link_options(crtpixel_ae PRIVATE "/DEF:${CMAKE_CURRENT_SOURCE_DIR}/src/ae/CrT.def" /MANIFEST:NO)
    endif()
    set_target_properties(crtpixel_ae PROPERTIES PREFIX "" SUFFIX ".aex" OUTPUT_NAME "CrT")
  else()
    message(STATUS "After Effects SDK not found; portable core only")
  endif()
endif()
if(NODE_EXECUTABLE)
  add_test(NAME ae_pipl_flag_contract COMMAND ${NODE_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/validate_pipl_flags.js)
  add_test(NAME ae_pipl_metadata_contract COMMAND ${NODE_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/validate_pipl_metadata.js)
endif()
