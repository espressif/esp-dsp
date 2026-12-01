/*
 * SPDX-FileCopyrightText: 2026 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <malloc.h>

#include "unity.h"
#include "dsp_tests.h"
#include "dsps_add.h"
#include "dsps_mul.h"
#include "dsps_sub.h"

#if (dsps_add_s16_aes3_enabled == 1) && (dsps_mul_s16_aes3_enabled == 1) && (dsps_sub_s16_aes3_enabled == 1)

#define LEN 32
#define PAD 16
#define GUARD 32
#define ARENA (GUARD + 16 + (LEN * 2) + GUARD)

typedef esp_err_t (*fn_s16_t)(const int16_t *, const int16_t *, int16_t *, int, int, int, int, int);
typedef esp_err_t (*fn_s8_t)(const int8_t *, const int8_t *, int8_t *, int, int, int, int, int);

static void check_output(const char *name, int offset, const uint8_t *arena,
                          size_t out_off, size_t nbytes, const uint8_t *expect)
{
    char msg[96];

    for (size_t i = 0; i < out_off; i++) {
        if (arena[i] != 0xA5) {
            snprintf(msg, sizeof(msg), "%s off=%d guard_before[%u]=0x%02x",
                     name, offset, (unsigned)i, arena[i]);
            TEST_FAIL_MESSAGE(msg);
        }
    }
    for (size_t i = 0; i < nbytes; i++) {
        if (arena[out_off + i] != expect[i]) {
            snprintf(msg, sizeof(msg), "%s off=%d data[%u] got=0x%02x exp=0x%02x",
                     name, offset, (unsigned)i, arena[out_off + i], expect[i]);
            TEST_FAIL_MESSAGE(msg);
        }
    }
    for (size_t i = out_off + nbytes; i < ARENA; i++) {
        if (arena[i] != 0xA5) {
            snprintf(msg, sizeof(msg), "%s off=%d guard_after[%u]=0x%02x",
                     name, offset, (unsigned)i, arena[i]);
            TEST_FAIL_MESSAGE(msg);
        }
    }
}

static void run_s16(const char *name, fn_s16_t fn, fn_s16_t ref, const int *offsets, int n_off)
{
    int16_t *in1 = (int16_t *)memalign(16, (LEN + PAD) * sizeof(int16_t));
    int16_t *in2 = (int16_t *)memalign(16, (LEN + PAD) * sizeof(int16_t));
    int16_t *exp = (int16_t *)memalign(16, LEN * sizeof(int16_t));
    uint8_t *arena = (uint8_t *)memalign(16, ARENA);

    TEST_ASSERT_NOT_NULL(in1);
    TEST_ASSERT_NOT_NULL(in2);
    TEST_ASSERT_NOT_NULL(exp);
    TEST_ASSERT_NOT_NULL(arena);

    for (int i = 0; i < LEN + PAD; i++) {
        in1[i] = (int16_t)(100 + i);
        in2[i] = (int16_t)(i + 1);
    }
    TEST_ASSERT_EQUAL(ESP_OK, ref(in1, in2, exp, LEN, 1, 1, 1, 0));

    for (int k = 0; k < n_off; k++) {
        int offset = offsets[k];
        size_t out_off = GUARD + (size_t)offset;
        memset(arena, 0xA5, ARENA);
        TEST_ASSERT_EQUAL(ESP_OK, fn(in1, in2, (int16_t *)(arena + out_off), LEN, 1, 1, 1, 0));
        check_output(name, offset, arena, out_off, LEN * sizeof(int16_t), (const uint8_t *)exp);
    }

    free(in1);
    free(in2);
    free(exp);
    free(arena);
}

static void run_s8(const char *name, fn_s8_t fn, fn_s8_t ref, const int *offsets, int n_off)
{
    int8_t *in1 = (int8_t *)memalign(16, (LEN + PAD) * sizeof(int8_t));
    int8_t *in2 = (int8_t *)memalign(16, (LEN + PAD) * sizeof(int8_t));
    int8_t *exp = (int8_t *)memalign(16, LEN * sizeof(int8_t));
    uint8_t *arena = (uint8_t *)memalign(16, ARENA);

    TEST_ASSERT_NOT_NULL(in1);
    TEST_ASSERT_NOT_NULL(in2);
    TEST_ASSERT_NOT_NULL(exp);
    TEST_ASSERT_NOT_NULL(arena);

    for (int i = 0; i < LEN + PAD; i++) {
        in1[i] = (int8_t)(20 + (i % 5));
        in2[i] = (int8_t)(1 + (i % 3));
    }
    TEST_ASSERT_EQUAL(ESP_OK, ref(in1, in2, exp, LEN, 1, 1, 1, 0));

    for (int k = 0; k < n_off; k++) {
        int offset = offsets[k];
        size_t out_off = GUARD + (size_t)offset;
        memset(arena, 0xA5, ARENA);
        TEST_ASSERT_EQUAL(ESP_OK, fn(in1, in2, (int8_t *)(arena + out_off), LEN, 1, 1, 1, 0));
        check_output(name, offset, arena, out_off, LEN * sizeof(int8_t), (const uint8_t *)exp);
    }

    free(in1);
    free(in2);
    free(exp);
    free(arena);
}

TEST_CASE("dsps aes3 fixed-point unaligned output", "[dsps][aes3_unaligned]")
{
    const int off16[] = {0, 2, 4, 6, 8, 10, 12, 14};
    const int off8[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15};

    run_s16("add_s16", dsps_add_s16_aes3, dsps_add_s16_ansi, off16, 8);
    run_s16("mul_s16", dsps_mul_s16_aes3, dsps_mul_s16_ansi, off16, 8);
    run_s16("sub_s16", dsps_sub_s16_aes3, dsps_sub_s16_ansi, off16, 8);
    run_s8("add_s8", dsps_add_s8_aes3, dsps_add_s8_ansi, off8, 16);
    run_s8("mul_s8", dsps_mul_s8_aes3, dsps_mul_s8_ansi, off8, 16);
    run_s8("sub_s8", dsps_sub_s8_aes3, dsps_sub_s8_ansi, off8, 16);
}

#endif
