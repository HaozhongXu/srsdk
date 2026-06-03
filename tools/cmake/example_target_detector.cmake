# ==============================================================================
# Target Detector Module (Example Builds)
# ==============================================================================
# Detects active firmware core from:
#   CONFIG_SYNA_CORE_<CORE>
#
# Derives:
#   CONFIG_SYNA_CORE
#   CONFIG_SYNA_CPU
# ==============================================================================

function(detect_target_config)

    get_cmake_property(_all_vars VARIABLES)
    set(TARGET_SELECTED "")

    # ----------------------------------------------------------
    # Detect firmware core
    # ----------------------------------------------------------
    foreach(_var ${_all_vars})
        if(_var MATCHES "^CONFIG_SYNA_CORE_(.+)$" AND ${_var})
            set(TARGET_SELECTED "${CMAKE_MATCH_1}")
            break()
        endif()
    endforeach()

    # ----------------------------------------------------------
    # Validation
    # ----------------------------------------------------------
    if(TARGET_SELECTED STREQUAL "")
        message(FATAL_ERROR
            "No target CPU selected. Enable exactly one CONFIG_SYNA_CORE_<CORE> option."
        )
    endif()

    # ----------------------------------------------------------
    # Derive exported configuration
    # ----------------------------------------------------------
    string(TOLOWER "${TARGET_SELECTED}" DERIVED_SYNA_CORE)
    string(REGEX REPLACE "^C" "Cortex-" DERIVED_SYNA_CPU "${TARGET_SELECTED}")

    set(CONFIG_SYNA_CORE "${DERIVED_SYNA_CORE}" PARENT_SCOPE)
    set(CONFIG_SYNA_CPU  "${DERIVED_SYNA_CPU}"  PARENT_SCOPE)

    # ----------------------------------------------------------
    # Logging
    # ----------------------------------------------------------
    message(STATUS "Target Configuration (Example):")
    message(STATUS "    SYNA_CORE : ${DERIVED_SYNA_CORE}")
    message(STATUS "    SYNA_CPU  : ${DERIVED_SYNA_CPU}")

endfunction()
