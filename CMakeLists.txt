set(cpu ${IDF_TARGET})
if(cpu MATCHES "^esp32" AND NOT cpu MATCHES "^esp32s[23]$" AND NOT cpu STREQUAL "esp32")
    set(cpu "esp32c3")
endif()

set(srcs "lib/src/bsec2.cpp" "lib/src/commMux/commMux.cpp")
# Bosch's esp32c3 build is soft-float; RISC-V targets with an FPU (ESP32-S31, P4, H4) use the
# single-float ABI. See hardfloat/bundle_libalgobsec.py.
if(cpu STREQUAL "esp32c3" AND CONFIG_SOC_CPU_HAS_FPU)
    set(hardfloat ON)
    list(APPEND srcs "hardfloat/bsec_float_shims.c")
endif()

idf_component_register(
  SRCS ${srcs}
  INCLUDE_DIRS "lib/src/inc" "lib/src"
  REQUIRES Bosch-BME68x-Library
)

message(STATUS "CPU variant: ${cpu}")
set(algobsec "${CMAKE_CURRENT_LIST_DIR}/lib/src/${cpu}/libalgobsec.a")

if(hardfloat)
    message(STATUS "Linking the soft-float esp32c3 libalgobsec.a with FPU float shims")
    idf_build_get_property(python PYTHON)
    set(script "${CMAKE_CURRENT_LIST_DIR}/hardfloat/bundle_libalgobsec.py")
    set(bundle "${CMAKE_CURRENT_BINARY_DIR}/libalgobsec_bundle.o")
    add_custom_command(
        OUTPUT "${bundle}"
        COMMAND "${python}" "${script}" "${CMAKE_C_COMPILER}" "${CMAKE_NM}" "${CMAKE_OBJCOPY}"
                "${algobsec}" "${bundle}"
        DEPENDS "${algobsec}" "${script}"
        COMMENT "Linking libalgobsec.a with its float calls sent to the FPU shims"
        VERBATIM)
    add_custom_target(bsec2_libalgobsec_bundle DEPENDS "${bundle}")
    add_dependencies(${COMPONENT_LIB} bsec2_libalgobsec_bundle)
    set(algobsec "${bundle}")
    # The bundle comes after this component's archive on the link line, so pull the shims in
    # up front; and ld refuses to mix float ABIs unless told the boundary is safe.
    target_link_libraries(${COMPONENT_LIB} INTERFACE "-u bsec_float_shims_anchor" "-Wl,--no-warn-mismatch")
endif()
target_link_libraries(${COMPONENT_LIB} PRIVATE "${algobsec}")
