# SPDX-FileCopyrightText: 2025-2026 Espressif Systems (Shanghai) CO LTD
# SPDX-License-Identifier: Apache-2.0
#
# Project-level override of the builtin ESP-IDF `mbedtls` component.
#

idf_component_get_property(_idf_mbedtls_dir mbedtls COMPONENT_OVERRIDEN_DIR)
get_filename_component(_this_dir "${CMAKE_CURRENT_LIST_DIR}" ABSOLUTE)
set(_ovr_dir "")
if(_idf_mbedtls_dir)
    get_filename_component(_ovr_dir "${_idf_mbedtls_dir}" ABSOLUTE)
endif()
if(NOT _idf_mbedtls_dir OR _ovr_dir STREQUAL _this_dir)
    idf_build_get_property(_idf_root IDF_PATH)
    set(_idf_mbedtls_dir "${_idf_root}/components/mbedtls")
endif()

# ── Which mbedTLS source tree does this override compile? ─────────────────
# CONFIG_MBEDTLS_USE_BUNDLED_PQC (default y) selects it. The option is defined
# in the root esp-pqc Kconfig, under "Post-Quantum Cryptography (esp-pqc)" ->
# "mbedTLS", not in this dir's Kconfig:
#
#   y -> the local hybrid-PQC submodule (this dir's mbedtls/). This is the tree
#        that carries the TLS 1.3 hybrid PQC additions (X25519MLKEM768, ML-DSA-65).
#   n -> default ESP-IDF mbedTLS: the overridden $IDF_PATH/components/mbedtls tree,
#        exactly as if this override component did not exist.
#
if(CONFIG_MBEDTLS_USE_BUNDLED_PQC)
    if(NOT EXISTS "${CMAKE_CURRENT_LIST_DIR}/mbedtls/CMakeLists.txt")
        message(FATAL_ERROR
            "mbedtls override: CONFIG_MBEDTLS_USE_BUNDLED_PQC=y but the PQC mbedTLS "
            "submodule is missing at ${CMAKE_CURRENT_LIST_DIR}/mbedtls. "
            "Run: git submodule update --init --recursive")
    endif()
    message(STATUS "mbedtls: building BUNDLED hybrid-PQC submodule "
                   "(${CMAKE_CURRENT_LIST_DIR}/mbedtls)")

    set(_saved_component_dir "${COMPONENT_DIR}")
    set(COMPONENT_DIR "${_idf_mbedtls_dir}")
    include("${_idf_mbedtls_dir}/CMakeLists.txt")
    set(COMPONENT_DIR "${_saved_component_dir}")

    # ESP-IDF's CMakeLists registers its include dirs relative to COMPONENT_DIR, so they
    # point into ESP-IDF's mbedTLS tree, while add_subdirectory(mbedtls) builds the library
    # from the submodule. Components that use mbedtls would then compile against headers
    # that differ from the ones the library was built with. Point them at the submodule;
    # the port/ dirs belong to ESP-IDF's component and are left alone.
    set(_esp_pqc_bundled_dir "${CMAKE_CURRENT_LIST_DIR}/mbedtls")
    function(_esp_pqc_use_bundled_headers dirs_var)
        set(_out "")
        foreach(_dir ${${dirs_var}})
            if(NOT _dir MATCHES "^\\$<")  # leave generator expressions alone
                get_filename_component(_dir "${_dir}" ABSOLUTE BASE_DIR "${_idf_mbedtls_dir}")
                string(REPLACE "${_idf_mbedtls_dir}/mbedtls/" "${_esp_pqc_bundled_dir}/" _dir "${_dir}/")
                string(REGEX REPLACE "/$" "" _dir "${_dir}")
            endif()
            list(APPEND _out "${_dir}")
        endforeach()
        set(${dirs_var} "${_out}" PARENT_SCOPE)
    endfunction()

    foreach(_prop INCLUDE_DIRECTORIES INTERFACE_INCLUDE_DIRECTORIES)
        get_target_property(_dirs ${COMPONENT_LIB} ${_prop})
        if(_dirs)
            _esp_pqc_use_bundled_headers(_dirs)
            set_target_properties(${COMPONENT_LIB} PROPERTIES ${_prop} "${_dirs}")
        endif()
    endforeach()
    idf_component_get_property(_dirs mbedtls INCLUDE_DIRS)
    if(_dirs)
        _esp_pqc_use_bundled_headers(_dirs)
        idf_component_set_property(mbedtls INCLUDE_DIRS "${_dirs}")
    endif()
else()
    message(STATUS "mbedtls: building DEFAULT ESP-IDF mbedTLS "
                   "(${_idf_mbedtls_dir}/mbedtls); PQC additions disabled")

    # Read at call time by the macro; safe to (re)set on every pass.
    set(_pqc_idf_submodule "${_idf_mbedtls_dir}/mbedtls")

    get_property(_pqc_asd_overridden GLOBAL PROPERTY _pqc_mbedtls_add_subdir_overridden)
    if(NOT _pqc_asd_overridden)
        set_property(GLOBAL PROPERTY _pqc_mbedtls_add_subdir_overridden TRUE)
        macro(add_subdirectory _srcdir)
            get_filename_component(_pqc_leaf "${_srcdir}" NAME)
            if(_pqc_leaf STREQUAL "mbedtls")
                # Out-of-tree source needs an explicit binary dir; reuse the
                # caller's extra args if any, else default the binary dir.
                if("${ARGN}" STREQUAL "")
                    _add_subdirectory("${_pqc_idf_submodule}" "mbedtls")
                else()
                    _add_subdirectory("${_pqc_idf_submodule}" ${ARGN})
                endif()
            else()
                _add_subdirectory("${_srcdir}" ${ARGN})
            endif()
        endmacro()
    endif()

    set(_saved_component_dir "${COMPONENT_DIR}")
    set(COMPONENT_DIR "${_idf_mbedtls_dir}")
    include("${_idf_mbedtls_dir}/CMakeLists.txt")
    set(COMPONENT_DIR "${_saved_component_dir}")
endif()
