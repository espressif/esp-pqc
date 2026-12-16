/*
 * SPDX-FileCopyrightText: 2026 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

#include "esp_err.h"
#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initialize liboqs RNG with ESP-IDF hardware RNG
 *
 * This function registers ESP-IDF's hardware RNG (esp_fill_random) as the
 * random number generator for liboqs.
 *
 * @note If CONFIG_LIBOQS_AUTO_INIT_RNG is enabled, this is called automatically
 *       at startup and you don't need to call it manually.
 *
 * @return ESP_OK on success
 */
esp_err_t esp_liboqs_rng_init(void);

/**
 * @brief Custom RNG callback for liboqs using ESP32 hardware RNG
 *
 * This is the callback function registered with liboqs. It uses esp_fill_random()
 * to generate cryptographically secure random numbers.
 *
 * @param random_array Buffer to fill with random bytes
 * @param bytes_to_read Number of random bytes to generate
 */
void esp_liboqs_randombytes(uint8_t *random_array, size_t bytes_to_read);

/*
 * Allocator for the large ML-DSA / ML-KEM temporaries inside mldsa-native and
 * mlkem-native (CONFIG_LIBOQS_MLD/MLK_HEAP_TEMPORARIES). liboqs reaches it
 * through its allocator header hook (ports/esp_pqc_custom_alloc_hook.h).
 *
 * The app default uses the ESP-IDF heap (malloc/free). The functions are weak,
 * so a project can replace them, for example with a PSRAM or a static pool,
 * by defining the same two functions. The second-stage bootloader defines them
 * itself (pqc_boot_verify uses a TLSF pool).
 *
 * Put the override in a source file that the link always includes, for
 * example the file with app_main(), or in a component registered with
 * WHOLE_ARCHIVE. esp-pqc force-links the weak defaults, so the linker does not
 * pull in an archive member only to replace them, and it gives no error.
 */

/** Same contract as malloc(). Return NULL on failure. */
void *esp_pqc_custom_alloc(size_t size);

/** Same contract as free(). Must accept NULL. */
void esp_pqc_custom_free(void *ptr);

#ifdef __cplusplus
}
#endif
