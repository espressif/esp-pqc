/*
 * SPDX-FileCopyrightText: 2026 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: Apache-2.0
 */

/*
 * Cases for the ML-DSA and ML-KEM levels that the other files do not cover
 * (ML-DSA-44/87, ML-KEM-512/1024), and for the direct verify wrapper
 * esp_liboqs_mldsa_verify(). Every level uses the standalone Keccak and the
 * allocator hook of the ESP-IDF port, so each one needs its own on-device run.
 *
 * The cases call the per-level liboqs functions directly
 * (OQS_SIG_ml_dsa_XX_*, OQS_KEM_ml_kem_XXX_*), with no OQS_SIG or OQS_KEM
 * object. A level that the build leaves out has no case.
 */
#include "esp_liboqs.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "oqs/oqs.h"
#include "sdkconfig.h"
#include "unity.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const uint8_t MESSAGE[] = "esp-liboqs all-levels test message";
#define MESSAGE_LEN (sizeof(MESSAGE) - 1)

typedef OQS_STATUS (*sig_keypair_fn)(uint8_t *pk, uint8_t *sk);
typedef OQS_STATUS (*sig_sign_fn)(uint8_t *sig, size_t *sig_len,
                                  const uint8_t *msg, size_t msg_len,
                                  const uint8_t *sk);
typedef OQS_STATUS (*sig_verify_fn)(const uint8_t *msg, size_t msg_len,
                                    const uint8_t *sig, size_t sig_len,
                                    const uint8_t *pk);

typedef OQS_STATUS (*kem_keypair_fn)(uint8_t *pk, uint8_t *sk);
typedef OQS_STATUS (*kem_encaps_fn)(uint8_t *ct, uint8_t *ss,
                                    const uint8_t *pk);
typedef OQS_STATUS (*kem_decaps_fn)(uint8_t *ss, const uint8_t *ct,
                                    const uint8_t *sk);

/* keypair -> sign -> verify, then a flipped signature bit must fail. The
 * direct verify wrapper must agree on both results. */
static void mldsa_level_check(esp_liboqs_mldsa_level_t level, size_t pk_len,
                              size_t sk_len, size_t sig_len,
                              sig_keypair_fn keypair, sig_sign_fn sign,
                              sig_verify_fn verify) {
  uint8_t *pk = malloc(pk_len);
  uint8_t *sk = malloc(sk_len);
  uint8_t *s = malloc(sig_len);
  size_t slen = 0;
  TEST_ASSERT_NOT_NULL(pk);
  TEST_ASSERT_NOT_NULL(sk);
  TEST_ASSERT_NOT_NULL(s);

  TEST_ASSERT_EQUAL(OQS_SUCCESS, keypair(pk, sk));
  TEST_ASSERT_EQUAL(OQS_SUCCESS, sign(s, &slen, MESSAGE, MESSAGE_LEN, sk));
  TEST_ASSERT_TRUE(slen > 0 && slen <= sig_len);

  TEST_ASSERT_EQUAL(OQS_SUCCESS, verify(MESSAGE, MESSAGE_LEN, s, slen, pk));
  TEST_ASSERT_EQUAL(ESP_OK, esp_liboqs_mldsa_verify(level, MESSAGE, MESSAGE_LEN,
                                                    s, slen, pk));

  s[slen / 2] ^= 0x01;
  TEST_ASSERT_NOT_EQUAL(OQS_SUCCESS, verify(MESSAGE, MESSAGE_LEN, s, slen, pk));
  TEST_ASSERT_EQUAL(ESP_ERR_INVALID_STATE,
                    esp_liboqs_mldsa_verify(level, MESSAGE, MESSAGE_LEN, s,
                                            slen, pk));

  free(pk);
  free(sk);
  free(s);
}

/* keypair -> encaps -> decaps must agree, and a flipped ciphertext bit must
 * give a different shared secret (implicit rejection). */
static void mlkem_level_check(size_t pk_len, size_t sk_len, size_t ct_len,
                              size_t ss_len, kem_keypair_fn keypair,
                              kem_encaps_fn encaps, kem_decaps_fn decaps) {
  uint8_t *pk = malloc(pk_len);
  uint8_t *sk = malloc(sk_len);
  uint8_t *ct = malloc(ct_len);
  uint8_t *ss_e = malloc(ss_len);
  uint8_t *ss_d = malloc(ss_len);
  TEST_ASSERT_NOT_NULL(pk);
  TEST_ASSERT_NOT_NULL(sk);
  TEST_ASSERT_NOT_NULL(ct);
  TEST_ASSERT_NOT_NULL(ss_e);
  TEST_ASSERT_NOT_NULL(ss_d);

  TEST_ASSERT_EQUAL(OQS_SUCCESS, keypair(pk, sk));
  TEST_ASSERT_EQUAL(OQS_SUCCESS, encaps(ct, ss_e, pk));
  TEST_ASSERT_EQUAL(OQS_SUCCESS, decaps(ss_d, ct, sk));
  TEST_ASSERT_EQUAL_HEX8_ARRAY(ss_e, ss_d, ss_len);

  ct[ct_len / 2] ^= 0x01;
  TEST_ASSERT_EQUAL(OQS_SUCCESS, decaps(ss_d, ct, sk));
  TEST_ASSERT_NOT_EQUAL(0, memcmp(ss_e, ss_d, ss_len));

  free(pk);
  free(sk);
  free(ct);
  free(ss_e);
  free(ss_d);
}

#if defined(OQS_ENABLE_SIG_ml_dsa_44)
TEST_CASE("ML-DSA-44 sign/verify, tamper and direct verify",
          "[liboqs][sig][levels]") {
  mldsa_level_check(ESP_LIBOQS_MLDSA_44, OQS_SIG_ml_dsa_44_length_public_key,
                    OQS_SIG_ml_dsa_44_length_secret_key,
                    OQS_SIG_ml_dsa_44_length_signature,
                    OQS_SIG_ml_dsa_44_keypair, OQS_SIG_ml_dsa_44_sign,
                    OQS_SIG_ml_dsa_44_verify);
}
#endif

#if defined(OQS_ENABLE_SIG_ml_dsa_65)
TEST_CASE("ML-DSA-65 sign/verify, tamper and direct verify",
          "[liboqs][sig][levels]") {
  mldsa_level_check(ESP_LIBOQS_MLDSA_65, OQS_SIG_ml_dsa_65_length_public_key,
                    OQS_SIG_ml_dsa_65_length_secret_key,
                    OQS_SIG_ml_dsa_65_length_signature,
                    OQS_SIG_ml_dsa_65_keypair, OQS_SIG_ml_dsa_65_sign,
                    OQS_SIG_ml_dsa_65_verify);
}
#endif

TEST_CASE("esp_liboqs_mldsa_verify rejects bad arguments",
          "[liboqs][sig][levels]") {
  uint8_t b[4] = {0};
  TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG,
                    esp_liboqs_mldsa_verify(ESP_LIBOQS_MLDSA_65, NULL, 0, b,
                                            sizeof(b), b));
  TEST_ASSERT_EQUAL(ESP_ERR_NOT_SUPPORTED,
                    esp_liboqs_mldsa_verify((esp_liboqs_mldsa_level_t)1, b,
                                            sizeof(b), b, sizeof(b), b));
}

#if defined(OQS_ENABLE_KEM_ml_kem_512)
TEST_CASE("ML-KEM-512 round-trip and tampered ciphertext",
          "[liboqs][kem][levels]") {
  mlkem_level_check(OQS_KEM_ml_kem_512_length_public_key,
                    OQS_KEM_ml_kem_512_length_secret_key,
                    OQS_KEM_ml_kem_512_length_ciphertext,
                    OQS_KEM_ml_kem_512_length_shared_secret,
                    OQS_KEM_ml_kem_512_keypair, OQS_KEM_ml_kem_512_encaps,
                    OQS_KEM_ml_kem_512_decaps);
}
#endif

#if defined(OQS_ENABLE_KEM_ml_kem_1024)
TEST_CASE("ML-KEM-1024 round-trip and tampered ciphertext",
          "[liboqs][kem][levels]") {
  mlkem_level_check(OQS_KEM_ml_kem_1024_length_public_key,
                    OQS_KEM_ml_kem_1024_length_secret_key,
                    OQS_KEM_ml_kem_1024_length_ciphertext,
                    OQS_KEM_ml_kem_1024_length_shared_secret,
                    OQS_KEM_ml_kem_1024_keypair, OQS_KEM_ml_kem_1024_encaps,
                    OQS_KEM_ml_kem_1024_decaps);
}
#endif

/* ML-DSA-87 keeps the largest temporaries (an 8x7 matrix, about 56 KB with
 * the other vectors). With the heap allocator they are off the stack. The
 * stack-only configuration does not size its task for this level, so these
 * cases run only with heap-backed temporaries. */
#if defined(OQS_ENABLE_SIG_ml_dsa_87) &&                                       \
    defined(CONFIG_LIBOQS_MLD_HEAP_TEMPORARIES)
TEST_CASE("ML-DSA-87 sign/verify, tamper and direct verify",
          "[liboqs][sig][levels]") {
  mldsa_level_check(ESP_LIBOQS_MLDSA_87, OQS_SIG_ml_dsa_87_length_public_key,
                    OQS_SIG_ml_dsa_87_length_secret_key,
                    OQS_SIG_ml_dsa_87_length_signature,
                    OQS_SIG_ml_dsa_87_keypair, OQS_SIG_ml_dsa_87_sign,
                    OQS_SIG_ml_dsa_87_verify);
}

#define MLDSA87_SMALL_STACK_BYTES (16 * 1024)

typedef struct {
  volatile int ret;
  volatile UBaseType_t hwm;
  SemaphoreHandle_t done;
} small_ctx_t;

static void mldsa87_small_stack_task(void *arg) {
  small_ctx_t *c = (small_ctx_t *)arg;
  uint8_t *pk = malloc(OQS_SIG_ml_dsa_87_length_public_key);
  uint8_t *sk = malloc(OQS_SIG_ml_dsa_87_length_secret_key);
  uint8_t *s = malloc(OQS_SIG_ml_dsa_87_length_signature);
  size_t slen = 0;
  if (pk && sk && s && OQS_SIG_ml_dsa_87_keypair(pk, sk) == OQS_SUCCESS &&
      OQS_SIG_ml_dsa_87_sign(s, &slen, MESSAGE, MESSAGE_LEN, sk) ==
          OQS_SUCCESS &&
      esp_liboqs_mldsa_verify(ESP_LIBOQS_MLDSA_87, MESSAGE, MESSAGE_LEN, s,
                              slen, pk) == ESP_OK) {
    c->ret = 0;
  } else {
    c->ret = -1;
  }
  free(pk);
  free(sk);
  free(s);
  c->hwm = uxTaskGetStackHighWaterMark(NULL);
  xSemaphoreGive(c->done);
  vTaskDelete(NULL);
}

TEST_CASE("ML-DSA-87 runs in a 16 KB task (heap-backed)",
          "[liboqs][mem][levels]") {
  small_ctx_t c = {.ret = -99, .hwm = 0, .done = xSemaphoreCreateBinary()};
  TEST_ASSERT_NOT_NULL(c.done);

  BaseType_t ok = xTaskCreate(mldsa87_small_stack_task, "mldsa87_small",
                              MLDSA87_SMALL_STACK_BYTES, &c, 5, NULL);
  TEST_ASSERT_EQUAL(pdPASS, ok);
  TEST_ASSERT_EQUAL(pdTRUE, xSemaphoreTake(c.done, pdMS_TO_TICKS(60000)));

  /* Let the idle task reclaim the worker's stack before the heap-leak check. */
  vTaskDelay(pdMS_TO_TICKS(100));

  printf("ML-DSA-87 in %d-byte task: ret=%d, stack HWM=%u bytes free\n",
         MLDSA87_SMALL_STACK_BYTES, c.ret,
         (unsigned)c.hwm * (unsigned)sizeof(StackType_t));
  TEST_ASSERT_EQUAL_MESSAGE(0, c.ret,
                            "ML-DSA-87 sign/verify failed in small task");
  TEST_ASSERT_GREATER_THAN_MESSAGE(0, c.hwm,
                                   "task came within a hair of overflow");

  vSemaphoreDelete(c.done);
}
#endif /* OQS_ENABLE_SIG_ml_dsa_87 && CONFIG_LIBOQS_MLD_HEAP_TEMPORARIES */
