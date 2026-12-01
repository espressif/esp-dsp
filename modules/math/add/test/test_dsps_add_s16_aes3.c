/*
 * SPDX-FileCopyrightText: 2024 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "unity.h"
#include "dsp_platform.h"
#include "esp_log.h"
#include <malloc.h>

#include "dsps_add.h"
#include "esp_attr.h"
#include "dsp_tests.h"

#if (dsps_add_s16_aes3_enabled == 1)

static const char *TAG = "dsps_add";
TEST_CASE("dsps_add_s16_aes3 functionality", "[dsps]")
{
    int n = 64;
    int16_t *x = (int16_t *)memalign(16, n * sizeof(int16_t));
    int16_t *y = (int16_t *)memalign(16, n * sizeof(int16_t));
    int32_t temp;
    int shift = 0;
    for (int i = 0 ; i < n ; i++) {
        x[i] = i << 4;
        temp = ((int32_t)x[i] + (int32_t)x[i]) >> shift;
        y[i] = temp;
    }

    dsps_add_s16_aes3(x, x, x, n, 1, 1, 1, shift);
    for (int i = 0 ; i < n ; i++) {
        ESP_LOGD(TAG, "x[%i] = %i  %i", i, x[i], y[i]);
        if (x[i] != y[i]) {
            TEST_ASSERT_EQUAL(x[i], y[i]);
        }
    }
    free(x);
    free(y);
}

TEST_CASE("dsps_add_s16_aes3 benchmark", "[dsps]")
{
    const int n = 2048;
    int16_t *x = (int16_t *)memalign(16, n * sizeof(int16_t));
    for (int i = 0 ; i < n ; i++) {
        x[i] = i << 4;
    }

    unsigned int start_b = dsp_get_cpu_cycle_count();
    dsps_add_s16_aes3(x, x, x, n, 1, 1, 1, 0);
    unsigned int end_b = dsp_get_cpu_cycle_count();

    float cycles = end_b - start_b;
    ESP_LOGI(TAG, "dsps_add_s16_aes3 - %f cycles per sample \n", cycles);
    free(x);

}

/*
 * Aligned fast path: both steps and the output step are 1, both inputs are
 * 16-byte aligned, len is a multiple of 8, and shift is 0..16. The output
 * pointer is 16-byte aligned here as well so the 128-bit store covers exactly
 * the result buffer. A length that is not a multiple of 8 takes the scalar
 * path for the whole call; there is no SIMD tail.
 *
 * Shifts below 0 or above 16 stay on the scalar logical shift and are outside
 * this case. At shift 17, arithmetic and logical shifts of a negative sum can
 * already disagree.
 *
 * The inputs are exactly len samples. The removed fused load read 16 bytes
 * past input1. Guard bytes cannot see that read, and this case does not set a
 * watchpoint. It checks the arithmetic result, the output bounds, and that
 * the inputs are unchanged.
 */
static int16_t add_s16_low16(int16_t a, int16_t b, int shift)
{
    int32_t sum = (int32_t)a + (int32_t)b;
    return (int16_t)((uint32_t)sum >> (unsigned)shift);
}

static void check_known_results(void)
{
    static const struct {
        int16_t a;
        int16_t b;
        int shift;
        int16_t exp;
    } known[] = {
        {32767, 1, 0, -32768},
        {-32768, -1, 0, 32767},
        {32767, 32767, 0, -2},
        {-32768, -32768, 0, 0},
        {30000, 10000, 0, -25536},
        {-30000, -10000, 0, 25536},
        {32767, -32768, 0, -1},
        {0, 0, 0, 0},
        {32767, 1, 1, 16384},
        {-32768, -1, 1, -16385},
        {32767, 32767, 1, 32767},
        {-32768, -32768, 1, -32768},
        {30000, 10000, 1, 20000},
        {-30000, -10000, 1, -20000},
        {32767, -32768, 1, -1},
        {0, 0, 1, 0},
        {1000, 1000, 1, 1000},
        {-1, -1, 16, -1},
        {30000, 10000, 7, 312},
    };

    for (size_t i = 0; i < sizeof(known) / sizeof(known[0]); i++) {
        int16_t got = add_s16_low16(known[i].a, known[i].b, known[i].shift);
        if (got != known[i].exp) {
            char msg[80];
            snprintf(msg, sizeof(msg), "reference %d + %d >> %d got %d exp %d",
                     (int)known[i].a, (int)known[i].b, known[i].shift, (int)got, (int)known[i].exp);
            TEST_FAIL_MESSAGE(msg);
        }
    }
}

static void run_simd_pattern(const int16_t *pat_a, const int16_t *pat_b, int npat,
                             int n, int shift, int *checked, int *fails)
{
    const int guard = 16;
    int16_t *in1 = (int16_t *)memalign(16, (size_t)n * sizeof(int16_t));
    int16_t *in2 = (int16_t *)memalign(16, (size_t)n * sizeof(int16_t));
    int16_t *saved1 = (int16_t *)malloc((size_t)n * sizeof(int16_t));
    int16_t *saved2 = (int16_t *)malloc((size_t)n * sizeof(int16_t));
    int16_t *ansi = (int16_t *)malloc((size_t)n * sizeof(int16_t));
    uint8_t *arena = (uint8_t *)memalign(16, (size_t)guard + (size_t)n * sizeof(int16_t) + (size_t)guard);
    int16_t *out;
    esp_err_t err_aes3;
    esp_err_t err_ansi;

    TEST_ASSERT_NOT_NULL(in1);
    TEST_ASSERT_NOT_NULL(in2);
    TEST_ASSERT_NOT_NULL(saved1);
    TEST_ASSERT_NOT_NULL(saved2);
    TEST_ASSERT_NOT_NULL(ansi);
    TEST_ASSERT_NOT_NULL(arena);

    out = (int16_t *)(arena + guard);
    TEST_ASSERT_EQUAL_UINT32(0, ((uintptr_t)in1 | (uintptr_t)in2 | (uintptr_t)out) & 15);
    TEST_ASSERT_EQUAL_INT(0, n & 7);

    for (int i = 0; i < n; i++) {
        in1[i] = pat_a[i % npat];
        in2[i] = pat_b[i % npat];
    }
    memcpy(saved1, in1, (size_t)n * sizeof(int16_t));
    memcpy(saved2, in2, (size_t)n * sizeof(int16_t));
    memset(arena, 0xA5, (size_t)guard + (size_t)n * sizeof(int16_t) + (size_t)guard);

    err_aes3 = dsps_add_s16_aes3(in1, in2, out, n, 1, 1, 1, shift);
    err_ansi = dsps_add_s16_ansi(in1, in2, ansi, n, 1, 1, 1, shift);
    if (err_aes3 != ESP_OK || err_ansi != ESP_OK) {
        printf("FAIL len=%d shift=%d err aes3=%d ansi=%d\n", n, shift, (int)err_aes3, (int)err_ansi);
        (*fails)++;
    }

    for (int i = 0; i < n; i++) {
        int16_t exp = add_s16_low16(saved1[i], saved2[i], shift);
        (*checked)++;
        if (ansi[i] != exp || out[i] != exp) {
            if (*fails < 8) {
                printf("FAIL len=%d shift=%d i=%d a=%d b=%d aes3=%d ansi=%d exp=%d\n",
                       n, shift, i, (int)saved1[i], (int)saved2[i], (int)out[i], (int)ansi[i], (int)exp);
            }
            (*fails)++;
        }
    }

    if (memcmp(in1, saved1, (size_t)n * sizeof(int16_t)) != 0 ||
            memcmp(in2, saved2, (size_t)n * sizeof(int16_t)) != 0) {
        printf("FAIL len=%d shift=%d input changed\n", n, shift);
        (*fails)++;
    }
    for (int i = 0; i < guard; i++) {
        if (arena[i] != 0xA5 || arena[guard + n * (int)sizeof(int16_t) + i] != 0xA5) {
            printf("FAIL len=%d shift=%d output guard %d\n", n, shift, i);
            (*fails)++;
            break;
        }
    }

    free(in1);
    free(in2);
    free(saved1);
    free(saved2);
    free(ansi);
    free(arena);
}

TEST_CASE("dsps_add_s16_aes3 simd arithmetic", "[dsps][add_s16_simd]")
{
    static const int16_t pat_a[] = {
        32767, -32768, 32767, -32768, 30000, -30000, 32767, 0,
    };
    static const int16_t pat_b[] = {
        1, -1, 32767, -32768, 10000, -10000, -32768, 0,
    };
    static const int16_t pat2_a[] = {
        -1, 1000, 32766, -32767, 16384, 20000, 1, -256,
    };
    static const int16_t pat2_b[] = {
        -1, 1000, 1, -1, 16384, 20000, -1, 255,
    };
    static const int shifts[] = {0, 1, 2, 4, 7, 8, 15, 16};
    static const int lens[] = {8, 16, 32, 64, 128};
    const int16_t *pats_a[] = {pat_a, pat2_a};
    const int16_t *pats_b[] = {pat_b, pat2_b};
    int checked = 0;
    int fails = 0;

    check_known_results();

    for (int p = 0; p < 2; p++) {
        for (size_t li = 0; li < sizeof(lens) / sizeof(lens[0]); li++) {
            for (size_t si = 0; si < sizeof(shifts) / sizeof(shifts[0]); si++) {
                run_simd_pattern(pats_a[p], pats_b[p], 8, lens[li], shifts[si], &checked, &fails);
            }
        }
    }

    printf("add_s16_aes3 simd regression calls=%d elements=%d fails=%d\n",
           2 * (int)(sizeof(lens) / sizeof(lens[0])) * (int)(sizeof(shifts) / sizeof(shifts[0])),
           checked, fails);
    TEST_ASSERT_EQUAL_MESSAGE(0, fails, "dsps_add_s16_aes3 simd arithmetic mismatches");
}

#endif // (dsps_add_s16_aes3_enabled == 1)
