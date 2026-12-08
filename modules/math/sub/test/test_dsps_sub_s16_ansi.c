/*
 * SPDX-FileCopyrightText: 2018-2024 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <string.h>
#include "unity.h"
#include "dsp_platform.h"
#include "esp_log.h"

#include "dsp_tests.h"
#include "dsps_sub.h"
#include "esp_attr.h"

static const char *TAG = "dsps_sub";

TEST_CASE("dsps_sub_s16_ansi functionality", "[dsps]")
{
    int n = 64;
    int16_t x[n];
    int16_t y[n];
    int32_t temp;
    int shift = 0;
    for (int i = 0 ; i < n ; i++) {
        x[i] = i << 4;
        temp = ((int32_t)x[i] - (int32_t)x[i]) >> shift;
        y[i] = temp;
    }

    dsps_sub_s16_ansi(x, x, x, n, 1, 1, 1, shift);
    for (int i = 0 ; i < n ; i++) {
        ESP_LOGD(TAG, "x[%i] = %i  %i", i, x[i], y[i]);
        if (x[i] != y[i]) {
            TEST_ASSERT_EQUAL(x[i], y[i]);
        }
    }
}

TEST_CASE("dsps_sub_s16 functionality", "[dsps]")
{
    const int lengths[] = {7, 8, 9, 16, 64};
    const int shifts[] = {0, 1, 4};
    for (int s = 0 ; s < 3 ; s++) {
        for (int li = 0 ; li < 5 ; li++) {
            int n = lengths[li];
            int shift = shifts[s];
            int16_t a[64];
            int16_t b[64];
            int16_t out[64];
            for (int i = 0 ; i < n ; i++) {
                a[i] = (int16_t)((i % 17) * 40);
                b[i] = (int16_t)((i % 13) * 30);
            }
            dsps_sub_s16(a, b, out, n, 1, 1, 1, shift);
            for (int i = 0 ; i < n ; i++) {
                int16_t expected = (int16_t)(((int32_t)a[i] - (int32_t)b[i]) >> shift);
                if (out[i] != expected) {
                    TEST_ASSERT_EQUAL(expected, out[i]);
                }
            }
        }
    }
}

TEST_CASE("dsps_sub_s16_ansi benchmark", "[dsps]")
{
    const int n = 256;
    int16_t x[n];
    for (int i = 0 ; i < n ; i++) {
        x[i] = i << 4;
    }

    unsigned int start_b = dsp_get_cpu_cycle_count();
    dsps_sub_s16_ansi(x, x, x, n, 1, 1, 1, 0);
    unsigned int end_b = dsp_get_cpu_cycle_count();

    float cycles = end_b - start_b;
    ESP_LOGI(TAG, "dsps_sub_s16_ansi - %f cycles per sample \n", cycles);
}

TEST_CASE("dsps_sub_s16 benchmark", "[dsps]")
{
    const int n = 256;
    int16_t x[n];
    for (int i = 0 ; i < n ; i++) {
        x[i] = i << 4;
    }

    unsigned int start_b = dsp_get_cpu_cycle_count();
    dsps_sub_s16(x, x, x, n, 1, 1, 1, 0);
    unsigned int end_b = dsp_get_cpu_cycle_count();

    float cycles = end_b - start_b;
    ESP_LOGI(TAG, "dsps_sub_s16 - %f cycles per sample \n", cycles);
}
