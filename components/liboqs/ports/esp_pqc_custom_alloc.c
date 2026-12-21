/*
 * SPDX-FileCopyrightText: 2026 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: Apache-2.0
 */

/* Default custom allocator for the app: the ESP-IDF heap. Weak, so a project
 * can replace it by defining the same functions (see esp_liboqs.h).
 * Not built into the bootloader, which defines its own. */

#include <stdlib.h>
#include "esp_liboqs.h"

__attribute__((weak)) void *esp_pqc_custom_alloc(size_t size)
{
    return malloc(size);
}

__attribute__((weak)) void esp_pqc_custom_free(void *ptr)
{
    free(ptr);
}
