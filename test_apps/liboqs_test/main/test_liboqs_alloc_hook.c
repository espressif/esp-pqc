/*
 * SPDX-FileCopyrightText: 2026 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: Apache-2.0
 */

/*
 * The large ML-DSA / ML-KEM temporaries must reach esp_pqc_custom_alloc() and
 * esp_pqc_custom_free() through the liboqs allocator header hook. This file
 * replaces the weak heap defaults with counting versions. The test component
 * is registered with WHOLE_ARCHIVE, so these strong definitions are always
 * linked and the whole test app uses them.
 */
#include "esp_liboqs.h"
#include "oqs/oqs.h"
#include "sdkconfig.h"
#include "unity.h"
#include <stdlib.h>

static volatile unsigned s_alloc_calls;
static volatile unsigned s_free_calls;

void *esp_pqc_custom_alloc(size_t size) {
  void *p = malloc(size);
  if (p != NULL) {
    s_alloc_calls++;
  }
  return p;
}

void esp_pqc_custom_free(void *ptr) {
  if (ptr != NULL) {
    s_free_calls++;
  }
  free(ptr);
}

__attribute__((unused)) static void reset_counters(void) {
  s_alloc_calls = 0;
  s_free_calls = 0;
}

#if defined(CONFIG_LIBOQS_MLD_HEAP_TEMPORARIES) && defined(OQS_ENABLE_SIG_ml_dsa_65)
TEST_CASE("ML-DSA-65 temporaries go through esp_pqc_custom_alloc",
          "[liboqs][mem][alloc_hook]") {
  static const uint8_t msg[] = "alloc hook";
  uint8_t *pk = malloc(OQS_SIG_ml_dsa_65_length_public_key);
  uint8_t *sk = malloc(OQS_SIG_ml_dsa_65_length_secret_key);
  uint8_t *s = malloc(OQS_SIG_ml_dsa_65_length_signature);
  size_t slen = 0;
  TEST_ASSERT_NOT_NULL(pk);
  TEST_ASSERT_NOT_NULL(sk);
  TEST_ASSERT_NOT_NULL(s);

  reset_counters();
  TEST_ASSERT_EQUAL(OQS_SUCCESS, OQS_SIG_ml_dsa_65_keypair(pk, sk));
  TEST_ASSERT_EQUAL(OQS_SUCCESS,
                    OQS_SIG_ml_dsa_65_sign(s, &slen, msg, sizeof(msg), sk));
  TEST_ASSERT_EQUAL(OQS_SUCCESS,
                    OQS_SIG_ml_dsa_65_verify(msg, sizeof(msg), s, slen, pk));

  TEST_ASSERT_GREATER_THAN_UINT(0, s_alloc_calls);
  TEST_ASSERT_EQUAL_UINT(s_alloc_calls, s_free_calls);

  free(pk);
  free(sk);
  free(s);
}
#endif /* CONFIG_LIBOQS_MLD_HEAP_TEMPORARIES && OQS_ENABLE_SIG_ml_dsa_65 */

#if defined(CONFIG_LIBOQS_MLK_HEAP_TEMPORARIES) && defined(OQS_ENABLE_KEM_ml_kem_768)
TEST_CASE("ML-KEM-768 temporaries go through esp_pqc_custom_alloc",
          "[liboqs][mem][alloc_hook]") {
  uint8_t *pk = malloc(OQS_KEM_ml_kem_768_length_public_key);
  uint8_t *sk = malloc(OQS_KEM_ml_kem_768_length_secret_key);
  uint8_t *ct = malloc(OQS_KEM_ml_kem_768_length_ciphertext);
  uint8_t *ss_e = malloc(OQS_KEM_ml_kem_768_length_shared_secret);
  uint8_t *ss_d = malloc(OQS_KEM_ml_kem_768_length_shared_secret);
  TEST_ASSERT_NOT_NULL(pk);
  TEST_ASSERT_NOT_NULL(sk);
  TEST_ASSERT_NOT_NULL(ct);
  TEST_ASSERT_NOT_NULL(ss_e);
  TEST_ASSERT_NOT_NULL(ss_d);

  reset_counters();
  TEST_ASSERT_EQUAL(OQS_SUCCESS, OQS_KEM_ml_kem_768_keypair(pk, sk));
  TEST_ASSERT_EQUAL(OQS_SUCCESS, OQS_KEM_ml_kem_768_encaps(ct, ss_e, pk));
  TEST_ASSERT_EQUAL(OQS_SUCCESS, OQS_KEM_ml_kem_768_decaps(ss_d, ct, sk));

  TEST_ASSERT_GREATER_THAN_UINT(0, s_alloc_calls);
  TEST_ASSERT_EQUAL_UINT(s_alloc_calls, s_free_calls);

  free(pk);
  free(sk);
  free(ct);
  free(ss_e);
  free(ss_d);
}
#endif /* CONFIG_LIBOQS_MLK_HEAP_TEMPORARIES && OQS_ENABLE_KEM_ml_kem_768 */
