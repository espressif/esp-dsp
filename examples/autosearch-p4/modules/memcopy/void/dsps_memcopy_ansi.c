/*
 * SPDX-FileCopyrightText: 2026 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <stddef.h>
#include "dsps_memcopy.h"

void *dsps_memcopy_ansi(void *dst, const void *src, size_t n)
{
    unsigned char *out = dst;
    const unsigned char *in = src;

    for (size_t i = 0; i < n; i++) {
        out[i] = in[i];
    }
    return dst;
}
