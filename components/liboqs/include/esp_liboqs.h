/*
 * SPDX-FileCopyrightText: 2026 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

#include "esp_err.h"
#include <stdint.h>
#include <stddef.h>
#include <oqs/oqs.h>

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

/*
 * ML-DSA signature verification without an OQS_SIG object.
 *
 * The wrapper calls the liboqs verify function of the selected level
 * directly. It creates no OQS_SIG object, so it needs no allocation outside
 * the ML-DSA temporaries, which go through the allocator hook
 * (OQS_MLDSA_ALLOC_HEADER). This also suits a caller without a general heap,
 * such as the second-stage bootloader.
 *
 * Nothing references key generation or signing through this call, so the
 * linker drops that code from a verify-only image.
 *
 * The function is header-only, so it adds no source file to a project. A
 * level that liboqs does not build (Kconfig LIBOQS_SIG_ML_DSA_44/65/87)
 * returns ESP_ERR_NOT_SUPPORTED.
 */

/** ML-DSA parameter set. The value is the FIPS 204 level number. */
typedef enum {
    ESP_LIBOQS_MLDSA_44 = 44,
    ESP_LIBOQS_MLDSA_65 = 65,
    ESP_LIBOQS_MLDSA_87 = 87,
} esp_liboqs_mldsa_level_t;

/**
 * @brief Check a pure ML-DSA signature with an empty context string.
 *
 * Same result as OQS_SIG_verify() on an OQS_SIG object of that level.
 *
 * @param level      ML-DSA level (44, 65 or 87)
 * @param msg        Signed message
 * @param msg_len    Length of msg in bytes
 * @param sig        Signature
 * @param sig_len    Length of sig in bytes
 * @param public_key Public key of the level's size
 *
 * @return
 *     - ESP_OK: the signature is valid
 *     - ESP_ERR_INVALID_ARG: a pointer is NULL
 *     - ESP_ERR_INVALID_STATE: the signature is not valid
 *     - ESP_ERR_NOT_SUPPORTED: liboqs does not build this level
 */
static inline esp_err_t esp_liboqs_mldsa_verify(esp_liboqs_mldsa_level_t level,
                                                const uint8_t *msg, size_t msg_len,
                                                const uint8_t *sig, size_t sig_len,
                                                const uint8_t *public_key)
{
    OQS_STATUS st;

    if (msg == NULL || sig == NULL || public_key == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    switch (level) {
#if defined(OQS_ENABLE_SIG_ml_dsa_44)
    case ESP_LIBOQS_MLDSA_44:
        st = OQS_SIG_ml_dsa_44_verify(msg, msg_len, sig, sig_len, public_key);
        break;
#endif
#if defined(OQS_ENABLE_SIG_ml_dsa_65)
    case ESP_LIBOQS_MLDSA_65:
        st = OQS_SIG_ml_dsa_65_verify(msg, msg_len, sig, sig_len, public_key);
        break;
#endif
#if defined(OQS_ENABLE_SIG_ml_dsa_87)
    case ESP_LIBOQS_MLDSA_87:
        st = OQS_SIG_ml_dsa_87_verify(msg, msg_len, sig, sig_len, public_key);
        break;
#endif
    default:
        return ESP_ERR_NOT_SUPPORTED;
    }

    return (st == OQS_SUCCESS) ? ESP_OK : ESP_ERR_INVALID_STATE;
}

#ifdef __cplusplus
}
#endif
