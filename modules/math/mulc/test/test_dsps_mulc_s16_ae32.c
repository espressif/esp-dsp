// Copyright 2018-2019 Espressif Systems (Shanghai) PTE LTD
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#include <string.h>
#include "unity.h"
#include "dsp_platform.h"
#include "esp_log.h"

#include "dsp_tests.h"
#include "dsps_mulc.h"
#include "esp_attr.h"

static const char *TAG = "dsps_mulc";

TEST_CASE("dsps_mulc_s16 functionality", "[dsps]")
{
    const int lengths[] = {7, 8, 9, 16, 64};
    int16_t test_const = 0x2000;
    for (int li = 0 ; li < 5 ; li++) {
        int n = lengths[li];
        int16_t x[64];
        int16_t y[64];
        int16_t out[64];
        for (int i = 0 ; i < n ; i++) {
            x[i] = (int16_t)((i - n / 2) << 4);
            y[i] = (int16_t)(((int32_t)x[i] * (int32_t)test_const) >> 15);
        }

        dsps_mulc_s16(x, out, n, test_const, 1, 1);
        for (int i = 0 ; i < n ; i++) {
            if (out[i] != y[i]) {
                TEST_ASSERT_EQUAL(y[i], out[i]);
            }
        }
    }
}

TEST_CASE("dsps_mulc_s16 benchmark", "[dsps]")
{
    const int n = 256;
    int16_t x[n];
    for (int i = 0 ; i < n ; i++) {
        x[i] = i << 4;
    }

    unsigned int start_b = dsp_get_cpu_cycle_count();
    dsps_mulc_s16(x, x, n, 10, 1, 1);
    unsigned int end_b = dsp_get_cpu_cycle_count();

    float cycles = end_b - start_b;
    ESP_LOGI(TAG, "dsps_mulc_s16 - %f cycles per sample \n", cycles);
}
