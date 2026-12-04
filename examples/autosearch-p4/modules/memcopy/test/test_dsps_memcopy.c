/*
 * SPDX-FileCopyrightText: 2026 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <inttypes.h>
#include <malloc.h>
#include <stdint.h>
#include <string.h>

#include "unity.h"
#include "esp_cpu.h"
#include "dsps_memcopy.h"

#define CORNER_COUNT        200
#define COPY_LEN            1024
#define CANARY_BYTES        16
#define BENCH_LEN           1024
#define BENCH_REPEATS       200
#define BENCH_TRIALS        8

static void *aligned_alloc_16(size_t n)
{
    return memalign(16, n);
}

TEST_CASE("dsps_memcopy_ansi_functionality", "[memcopy]")
{
    const size_t arr_len = COPY_LEN;
    const size_t full_count = arr_len;

    uint8_t *dest_align = aligned_alloc_16(arr_len + CANARY_BYTES);
    uint8_t *src_align = aligned_alloc_16(arr_len);
    uint8_t *dest_unalign = malloc(arr_len + CANARY_BYTES);
    uint8_t *src_unalign = malloc(arr_len);
    TEST_ASSERT_NOT_NULL(dest_align);
    TEST_ASSERT_NOT_NULL(src_align);
    TEST_ASSERT_NOT_NULL(dest_unalign);
    TEST_ASSERT_NOT_NULL(src_unalign);

    for (size_t i = 0; i < arr_len; i++) {
        src_align[i] = (uint8_t)i;
        src_unalign[i] = (uint8_t)i;
    }
    memset(dest_align + arr_len, 0, CANARY_BYTES);
    memset(dest_unalign + arr_len, 0, CANARY_BYTES);

    for (int align = 0; align < 4; align++) {
        uint8_t *src;
        uint8_t *dest;
        switch (align) {
        case 0:
            src = src_align;
            dest = dest_align;
            break;
        case 1:
            src = src_align;
            dest = dest_unalign;
            break;
        case 2:
            src = src_unalign;
            dest = dest_align;
            break;
        default:
            src = src_unalign;
            dest = dest_unalign;
            break;
        }

        size_t byte_count[2] = {0, full_count - CORNER_COUNT};
        for (int range = 0; range < 2; range++) {
            for (int j = 0; j < CORNER_COUNT; j++) {
                memset(dest, 0, arr_len);
                byte_count[range]++;
                dsps_memcopy_ansi(dest, src, byte_count[range]);
                TEST_ASSERT_EQUAL_UINT8_ARRAY(src, dest, byte_count[range]);
                if (byte_count[range] < arr_len) {
                    TEST_ASSERT_EACH_EQUAL_UINT8(0, dest + byte_count[range], arr_len - byte_count[range]);
                }
                TEST_ASSERT_EACH_EQUAL_UINT8(0, dest + arr_len, CANARY_BYTES);
            }
        }
    }

    free(dest_align);
    free(src_align);
    free(dest_unalign);
    free(src_unalign);
}

static uint32_t measure_cycles(void *dest, const void *src, size_t n)
{
    uint32_t best = UINT32_MAX;
    for (int trial = 0; trial < BENCH_TRIALS; trial++) {
        uint32_t start = esp_cpu_get_cycle_count();
        for (int i = 0; i < BENCH_REPEATS; i++) {
            dsps_memcopy_ansi(dest, src, n);
        }
        uint32_t elapsed = esp_cpu_get_cycle_count() - start;
        uint32_t per_call = elapsed / BENCH_REPEATS;
        if (per_call < best) {
            best = per_call;
        }
    }
    return best;
}

TEST_CASE("dsps_memcopy_ansi_performance", "[memcopy]")
{
    uint8_t *src = malloc(BENCH_LEN);
    uint8_t *dest = malloc(BENCH_LEN);
    TEST_ASSERT_NOT_NULL(src);
    TEST_ASSERT_NOT_NULL(dest);
    for (size_t i = 0; i < BENCH_LEN; i++) {
        src[i] = (uint8_t)i;
    }

    uint32_t cycles = measure_cycles(dest, src, BENCH_LEN);
    TEST_ASSERT_EQUAL_UINT8_ARRAY(src, dest, BENCH_LEN);
    TEST_ASSERT_TRUE(cycles > 0);

    printf("\nBENCH_START cases=1\n");
    printf("CASE dsps_memcopy_ansi pass cycles=%" PRIu32 "\n", cycles);
    printf("BENCH_DONE cases=1 fails=0\n");

    free(src);
    free(dest);
}
