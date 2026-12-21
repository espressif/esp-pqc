/*
 * SPDX-FileCopyrightText: 2026 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: Apache-2.0
 */

/*
 * Allocator for the large per-call temporaries of mldsa-native and
 * mlkem-native. liboqs includes this header through its OQS_MLDSA_ALLOC_HEADER
 * and OQS_MLKEM_ALLOC_HEADER hooks when CONFIG_LIBOQS_MLD/MLK_HEAP_TEMPORARIES
 * is set. Both map to esp_pqc_custom_alloc() / esp_pqc_custom_free().
 *
 * mldsa-native and mlkem-native zeroize each buffer before they free it, and
 * they return an error if the allocation gives NULL, so a failed allocation
 * never overflows the task stack.
 */
#ifndef ESP_PQC_CUSTOM_ALLOC_HOOK_H
#define ESP_PQC_CUSTOM_ALLOC_HOOK_H

#include "esp_liboqs.h"

#define MLD_CUSTOM_ALLOC(v, T, N) T *v = (T *)esp_pqc_custom_alloc(sizeof(T) * (N))
#define MLD_CUSTOM_FREE(v, T, N) esp_pqc_custom_free(v)

#define MLK_CUSTOM_ALLOC(v, T, N) T *v = (T *)esp_pqc_custom_alloc(sizeof(T) * (N))
#define MLK_CUSTOM_FREE(v, T, N) esp_pqc_custom_free(v)

#endif /* ESP_PQC_CUSTOM_ALLOC_HOOK_H */
