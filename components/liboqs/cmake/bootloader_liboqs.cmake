# SPDX-FileCopyrightText: 2026 Espressif Systems (Shanghai) CO LTD
# SPDX-License-Identifier: Apache-2.0
#
# Bootloader-side liboqs build recipe (verify-only ML-DSA), included by the root esp-pqc CMakeLists.txt in its BOOTLOADER_BUILD branch (a project pulls esp-pqc into the bootloader via BOOTLOADER_EXTRA_COMPONENT_DIRS — no bootloader_components shim).

# This component's root is the parent of this cmake/ dir, independent of who includes us.
get_filename_component(UPSTREAM "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)

if(NOT EXISTS "${UPSTREAM}/liboqs/CMakeLists.txt")
    message(FATAL_ERROR "liboqs submodule not found at ${UPSTREAM}/liboqs — "
        "run 'git submodule update --init --recursive'.")
endif()

idf_component_register(
    SRCS "${UPSTREAM}/ports/esp_rand_adapter.c"
         "${UPSTREAM}/ports/esp_liboqs_init.c"
    INCLUDE_DIRS "${UPSTREAM}/include"
    REQUIRES esp_hw_support
    PRIV_REQUIRES esp_system
)

target_link_libraries(${COMPONENT_LIB} PRIVATE "-u esp_liboqs_init_include_impl")

# Only build liboqs if enabled in Kconfig
if(CONFIG_LIBOQS_ENABLED)

    message(STATUS "liboqs: Enabled for ${IDF_TARGET}")

    # ESP-IDF liboqs config + Kconfig algorithm selection; FORCE so the bootloader subproject cache always reflects current Kconfig.
    set(_OQS_OPT_FORCE "FORCE")
    include("${UPSTREAM}/cmake/oqs_kconfig_options.cmake")

    # The bootloader only verifies. It calls OQS_SIG_ml_dsa_*_verify() directly
    # (see esp_liboqs_mldsa_verify() in esp_liboqs.h), so the linker drops key generation and signing.

    # Large ML-DSA temporaries: the TLSF pool (esp_pqc_custom_alloc/esp_pqc_custom_free, defined by
    # the bootloader, through the liboqs allocator hook) or the stack.
    # REDUCE_RAM comes from OQS_MEMOPT_BUILD.
    if(CONFIG_PQC_MEM_TLSF)
        set(OQS_MLDSA_ALLOC_HEADER "esp_pqc_custom_alloc_hook.h" CACHE STRING "Bootloader TLSF pool" FORCE)
    else()
        set(OQS_MLDSA_ALLOC_HEADER "" CACHE STRING "Bootloader stack-only" FORCE)
    endif()
    if(CONFIG_PQC_MLD_REDUCE_RAM)
        set(OQS_MEMOPT_BUILD ON CACHE BOOL "From Kconfig" FORCE)
    else()
        set(OQS_MEMOPT_BUILD OFF CACHE BOOL "From Kconfig" FORCE)
    endif()

    macro(install)
    endmacro()

    macro(export)
    endmacro()

    # Same as the app-side build: the ports dir carries fips202_kyber.h and the
    # FIPS-202 glue headers the ML-DSA-65 custom-header hook resolves by name.
    include_directories("${UPSTREAM}/include" "${UPSTREAM}/ports")

    # ── Build the liboqs submodule directly ──────────────────────────
    # Without a build type, liboqs sets the project-wide one to Release, and its
    # -DNDEBUG removes every assert() of the bootloader (see the root CMakeLists.txt).
    set(CMAKE_BUILD_TYPE None)
    add_subdirectory("${UPSTREAM}/liboqs" "${CMAKE_CURRENT_BINARY_DIR}/liboqs_build" EXCLUDE_FROM_ALL)
    unset(CMAKE_BUILD_TYPE)

    # Disable PIC for all liboqs targets recursively
    function(disable_pic_for_all_targets dir)
        get_directory_property(subdirs DIRECTORY ${dir} SUBDIRECTORIES)
        foreach(subdir ${subdirs})
            disable_pic_for_all_targets(${subdir})
        endforeach()

        get_directory_property(targets DIRECTORY ${dir} BUILDSYSTEM_TARGETS)
        foreach(target ${targets})
            if(TARGET ${target})
                get_target_property(target_type ${target} TYPE)
                if(NOT target_type STREQUAL "UTILITY")
                    set_target_properties(${target} PROPERTIES POSITION_INDEPENDENT_CODE OFF)
                    target_compile_options(${target} PRIVATE -fno-pic)
                endif()
            endif()
        endforeach()
    endfunction()

    disable_pic_for_all_targets("${UPSTREAM}/liboqs")

    # Restore install() and export()
    macro(install)
        _install(${ARGV})
    endmacro()

    macro(export)
        _export(${ARGV})
    endmacro()

    # Add liboqs include directory to the component
    target_include_directories(${COMPONENT_LIB} PUBLIC
        "${CMAKE_CURRENT_BINARY_DIR}/liboqs_build/include"
    )

    # Link liboqs to the component
    target_link_libraries(${COMPONENT_LIB} PUBLIC oqs)

    # Make liboqs build before this component
    add_dependencies(${COMPONENT_LIB} oqs)

    # Compile liboqs with -O2 regardless of project optimization level
    target_compile_options(oqs PRIVATE -O2)

    # Status summary
    set(_mem_mode "Stack")
    if(CONFIG_PQC_MEM_TLSF)
        set(_mem_mode "TLSF heap")
    endif()
    set(_reduce "OFF")
    if(CONFIG_PQC_MLD_REDUCE_RAM)
        set(_reduce "ON")
    endif()
    message(STATUS "liboqs: memory=${_mem_mode}, REDUCE_RAM=${_reduce}")

    message(STATUS "liboqs: Build configuration complete")

endif()
