/*
 * SPDX-FileCopyrightText: 2026 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Copy n bytes from src to dst. Same contract as memcpy.
 */
void *dsps_memcopy_ansi(void *dst, const void *src, size_t n);

#ifdef __cplusplus
}
#endif
