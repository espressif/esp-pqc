/*
 * SPDX-FileCopyrightText: 2026 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: Apache-2.0
 */

/*
 * Memory that PQC verification borrows from the top of the app SRAM in TLSF
 * mode: the TLSF pool, then the call stack, up to PQC_SRAM_BOUNDARY.
 *
 * Also included by linker scripts, so use only macros with plain numbers here
 * (no casts and no integer suffixes).
 */
#ifndef PQC_MEM_LAYOUT_H
#define PQC_MEM_LAYOUT_H

#include "sdkconfig.h"

#if defined(CONFIG_PQC_MEM_TLSF)
/* Start of the bootloader iram_seg, which is also the end of the app SRAM. Must
 * match the assert in ld/<target>/bootloader.memory.ld.in. On ESP32-C3 the assert
 * has the IRAM address, and this is the DRAM address of the same memory. */
#if defined(CONFIG_IDF_TARGET_ESP32C5)
#define PQC_SRAM_BOUNDARY 0x40848ba0
#elif defined(CONFIG_IDF_TARGET_ESP32C6)
#define PQC_SRAM_BOUNDARY 0x40868910
#elif defined(CONFIG_IDF_TARGET_ESP32C3)
#define PQC_SRAM_BOUNDARY 0x3FCC8F10
#elif defined(CONFIG_IDF_TARGET_ESP32S31)
#define PQC_SRAM_BOUNDARY 0x2f0672b0
#else
#error "PQC_SRAM_BOUNDARY is not defined for this target"
#endif

#define PQC_TLSF_POOL_SIZE (CONFIG_PQC_TLSF_POOL_SIZE_KB * 1024)
#define PQC_STACK_SIZE (CONFIG_PQC_CALL_STACK_SIZE_KB * 1024)
#define PQC_TEMP_REGION_SIZE (PQC_TLSF_POOL_SIZE + PQC_STACK_SIZE)
#define PQC_TEMP_REGION_START (PQC_SRAM_BOUNDARY - PQC_TEMP_REGION_SIZE)
#define PQC_STACK_START (PQC_TEMP_REGION_START + PQC_TLSF_POOL_SIZE)
#define PQC_STACK_END (PQC_STACK_START + PQC_STACK_SIZE)
#endif /* CONFIG_PQC_MEM_TLSF */

#endif /* PQC_MEM_LAYOUT_H */
