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
#include "esp_dsp.h"
#include "dsp_platform.h"
#include "esp_log.h"
#include <malloc.h>

#include "dsps_view.h"
#include "dsps_fft2r.h"
#include "dsp_tests.h"
#include "dsp_err.h"
#include <math.h>

static const char *TAG = "dsps_fft2r_ae32_s16";


TEST_CASE("dsps_fft2r_sc16_aexx functionality", "[dsps]")
{
    int N = 1024;

    int16_t *data = (int16_t *)memalign(N, sizeof(int16_t) * N * 2 + 16);
    TEST_ASSERT_NOT_NULL(data);

    float *result_data = (float *)memalign(N, sizeof(float) * N * 2 + 16);
    TEST_ASSERT_NOT_NULL(result_data);


    int check_bin = 64;
    for (int i = 0 ; i < N ; i++) {
        data[i * 2 + 0] = (INT16_MAX) * sin(M_PI / N * check_bin * 2 * i) * 0.5 * (1 - cosf(i * 2 * M_PI / (float)(N - 1)));
        data[i * 2 + 1] = 0;
    }
    data[N * 2 + 0] = 0xdead;
    data[N * 2 + 1] = 0xbeef;
    esp_err_t ret = dsps_fft2r_init_sc16(NULL, CONFIG_DSP_MAX_FFT_SIZE);
    TEST_ESP_OK(ret);

    ESP_LOGI(TAG, "data address=%8.8"PRIx32"\n", (uint32_t)data);

    dsps_fft2r_sc16(data, N);
    unsigned int start_b = dsp_get_cpu_cycle_count();
    dsps_bit_rev_sc16_ansi(data, N);
    unsigned int end_b = dsp_get_cpu_cycle_count();


    for (int i = 0 ; i < N ; i++) {
        ESP_LOGD(TAG, "Data[%i] %04x\n", i / 2, data[i]);
    }

    float min = 10000;
    float max = -10000;
    int max_pos = 0;
    for (int i = 0 ; i < (N * 2) ; i++) {
        result_data[i] = data[i];
        result_data[i] = result_data[i] / INT16_MAX;
    }

    for (int i = 0 ; i < N ; i++) {
        result_data[i] = 10 * log10f(0.0000000000001 + result_data[i * 2 + 0] * result_data[i * 2 + 0] + result_data[i * 2 + 1] * result_data[i * 2 + 1]);
        if (result_data[i] < min) {
            min = result_data[i];
        }
        if (result_data[i] > max) {
            max = result_data[i];
            max_pos = i;
        }
        ESP_LOGD(TAG, "FFT Data[%i] =%8.4f dB", i, result_data[i]);
    }
    dsps_view_spectrum(result_data, N, -100, 0);
    float round_pow = round(max * 5);

    ESP_LOGI(TAG, "max_bin=%i, check_bin=%i, round_pow=%f\n", max_pos, check_bin, round_pow);


    if (max_pos < N / 2) {
        TEST_ASSERT_EQUAL( check_bin, max_pos);
    } else {
        TEST_ASSERT_EQUAL( N - check_bin, max_pos);
    }

    TEST_ASSERT_EQUAL( -12 * 5, round_pow);

    ESP_LOGI(TAG, "Calculation error is less then 0.2 dB");
    ESP_LOGI(TAG, "cycles - %i", end_b - start_b);
    dsps_fft2r_deinit_sc16();
    free(data);
    free(result_data);
}


TEST_CASE("dsps_fft2r_sc16_aexx overflow check", "[dsps]")
{
    int N = 1024;

    int16_t *data = (int16_t *)memalign(N, sizeof(int16_t) * N * 2 + 16);
    TEST_ASSERT_NOT_NULL(data);

    float *result_data = (float *)memalign(N, sizeof(float) * N * 2 + 16);
    TEST_ASSERT_NOT_NULL(result_data);

    int check_bin = 32;
    int bins_count = 4;
    for (int i = 0 ; i < N ; i++) {
        data[i * 2 + 0] = 0;
        data[i * 2 + 1] = 0;
        for (int n = 1; n <= bins_count ; n++ ) {
            data[i * 2 + 0] += (INT16_MAX) * cos(M_PI / N * check_bin * 2 * i * n) / bins_count;
            data[i * 2 + 1] += (INT16_MAX) * sin(M_PI / N * check_bin * 2 * i * n) / bins_count;
        }
    }

    esp_err_t ret = dsps_fft2r_init_sc16(NULL, CONFIG_DSP_MAX_FFT_SIZE);
    TEST_ESP_OK(ret);

    data[N * 2 + 0] = 0xdead;
    data[N * 2 + 1] = 0xbeef;

    dsps_fft2r_sc16(data, N);
    unsigned int start_b = dsp_get_cpu_cycle_count();
    dsps_bit_rev_sc16_ansi(data, N);
    unsigned int end_b = dsp_get_cpu_cycle_count();


    for (int i = 0 ; i < N ; i++) {
        ESP_LOGD(TAG, "Data[%i] %04x\n", i / 2, data[i]);
    }

    float min = 10000;
    float max = -10000;
    int max_pos = 0;
    for (int i = 0 ; i < (N * 2) ; i++) {
        result_data[i] = data[i];
        result_data[i] = result_data[i] / INT16_MAX;
    }

    for (int i = 0 ; i < N ; i++) {
        result_data[i] = 10 * log10f(0.0000000000001 + result_data[i * 2 + 0] * result_data[i * 2 + 0] + result_data[i * 2 + 1] * result_data[i * 2 + 1]);
        if (result_data[i] < min) {
            min = result_data[i];
        }
        if (result_data[i] > max) {
            max = result_data[i];
            max_pos = i;
        }
        ESP_LOGD(TAG, "FFT Data[%i] =%8.4f dB", i, result_data[i]);
    }
    dsps_view_spectrum(result_data, N, -100, 0);
    float round_pow = round(max * 5);

    float noise_pow = -100;
    for (int i = (bins_count * check_bin + 10) ; i < N ; i++) {
        if (result_data[i] > noise_pow) {
            noise_pow = result_data[i];
        }
    }
    ESP_LOGI(TAG, "max_bin=%i, check_bin=%i, round_pow=%f, noise power=%f\n", max_pos, check_bin, round_pow, noise_pow);

    if (noise_pow > (-65)) {
        TEST_ASSERT_MESSAGE (false, "Noise power is more than expected!");
    }
    if (((uint16_t *)data)[N * 2 + 0] != 0xdead) {
        TEST_ASSERT_MESSAGE (false, "Buffer overrun!");
    }
    if (((uint16_t *)data)[N * 2 + 1] != 0xbeef) {
        TEST_ASSERT_MESSAGE (false, "Buffer overrun!");
    }

    ESP_LOGI(TAG, "cycles - %i", end_b - start_b);
    dsps_fft2r_deinit_sc16();
    free(data);
    free(result_data);
}

TEST_CASE("dsps_fft2r_sc16_ae32 benchmark", "[dsps]")
{
    int16_t *data = (int16_t *)memalign(1024, sizeof(int16_t) * 1024 * 2);
    TEST_ASSERT_NOT_NULL(data);

    esp_err_t ret = dsps_fft2r_init_sc16(NULL, CONFIG_DSP_MAX_FFT_SIZE);
    TEST_ESP_OK(ret);

    for (int i = 5 ; i < 10 ; i++) {
        int N_check = 2 << i;
        unsigned int start_b = dsp_get_cpu_cycle_count();
        dsps_fft2r_sc16(data, N_check);

        unsigned int end_b = dsp_get_cpu_cycle_count();
        float total_b = end_b - start_b;
        float cycles = total_b;
        ESP_LOGI(TAG, "Benchmark dsps_fft2r_sc16_aexx - %6i cycles for %6i points FFT.", (int)cycles, N_check);
        float min_exec = 3;
        float max_exec = 330000 * 3;
        TEST_ASSERT_EXEC_IN_RANGE(min_exec, max_exec, cycles);
    }
    dsps_fft2r_deinit_sc16();
    free(data);
}

#if (dsps_fft2r_sc16_arp4_enabled == 1)

static void fill_sc16_tone(int16_t *data, int N, int bin)
{
    for (int i = 0; i < N; i++) {
        data[i * 2 + 0] = (int16_t)((INT16_MAX / 2) * sinf(2 * (float)M_PI * bin * i / N));
        data[i * 2 + 1] = (int16_t)((INT16_MAX / 4) * cosf(2 * (float)M_PI * bin * i / N));
    }
}

static void assert_sc16_close(const int16_t *got, const int16_t *ref, int n16, const char *where)
{
    int worst = 0;
    int worst_i = 0;
    for (int i = 0; i < n16; i++) {
        int diff = (int)got[i] - (int)ref[i];
        if (diff < 0) {
            diff = -diff;
        }
        if (diff > worst) {
            worst = diff;
            worst_i = i;
        }
    }
    if (worst > 16) {
        ESP_LOGE(TAG, "%s sample %d got %d ref %d diff %d", where, worst_i, got[worst_i], ref[worst_i], worst);
        TEST_ASSERT_MESSAGE(false, where);
    }
}

TEST_CASE("dsps_fft2r_sc16_arp4 contract and sizes", "[dsps]")
{
    dsps_fft2r_deinit_sc16();

    int16_t dummy[16] = {0};
    TEST_ASSERT_EQUAL(ESP_ERR_DSP_UNINITIALIZED, dsps_fft2r_sc16_arp4_(dummy, 16, dummy));
    TEST_ASSERT_EQUAL(ESP_ERR_DSP_INVALID_LENGTH, dsps_fft2r_sc16_arp4_(dummy, 0, dummy));
    TEST_ASSERT_EQUAL(ESP_ERR_DSP_INVALID_LENGTH, dsps_fft2r_sc16_arp4_(dummy, 6, dummy));
    TEST_ASSERT_EQUAL(ESP_ERR_DSP_INVALID_LENGTH, dsps_fft2r_sc16_arp4_(dummy, 100, dummy));

    const int max_n = 1024;
    TEST_ESP_OK(dsps_fft2r_init_sc16(NULL, CONFIG_DSP_MAX_FFT_SIZE));

    int16_t *in = (int16_t *)memalign(16, (max_n * 2 + 8) * sizeof(int16_t));
    int16_t *ansi = (int16_t *)memalign(16, max_n * 2 * sizeof(int16_t));
    int16_t *opt = (int16_t *)memalign(16, (max_n * 2 + 8) * sizeof(int16_t));
    TEST_ASSERT_NOT_NULL(in);
    TEST_ASSERT_NOT_NULL(ansi);
    TEST_ASSERT_NOT_NULL(opt);

    for (int N = 8; N <= max_n; N *= 2) {
        fill_sc16_tone(in, N, N / 8);
        memcpy(ansi, in, N * 2 * sizeof(int16_t));
        memcpy(opt, in, N * 2 * sizeof(int16_t));
        opt[N * 2 + 0] = (int16_t)0xdead;
        opt[N * 2 + 1] = (int16_t)0xbeef;

        TEST_ESP_OK(dsps_fft2r_sc16_ansi_(ansi, N, dsps_fft_w_table_sc16));
        TEST_ESP_OK(dsps_fft2r_sc16_arp4_(opt, N, dsps_fft_w_table_sc16));
        assert_sc16_close(opt, ansi, N * 2, "aligned fft");
        TEST_ASSERT_EQUAL_HEX16(0xdead, (uint16_t)opt[N * 2 + 0]);
        TEST_ASSERT_EQUAL_HEX16(0xbeef, (uint16_t)opt[N * 2 + 1]);
    }

    int16_t *unaligned = in + 1;
    for (int N = 8; N <= max_n; N *= 2) {
        fill_sc16_tone(opt, N, 3);
        memcpy(ansi, opt, N * 2 * sizeof(int16_t));
        memcpy(unaligned, opt, N * 2 * sizeof(int16_t));
        TEST_ESP_OK(dsps_fft2r_sc16_ansi_(ansi, N, dsps_fft_w_table_sc16));
        TEST_ESP_OK(dsps_fft2r_sc16_arp4_(unaligned, N, dsps_fft_w_table_sc16));
        assert_sc16_close(unaligned, ansi, N * 2, "unaligned data");
    }

    dsps_fft2r_deinit_sc16();

    int16_t *table = (int16_t *)malloc((max_n + 2) * sizeof(int16_t));
    TEST_ASSERT_NOT_NULL(table);
    table[0] = 1234;
    table[max_n + 1] = 5678;
    TEST_ESP_OK(dsps_fft2r_init_sc16(&table[1], max_n));

    fill_sc16_tone(in, max_n, 32);
    memcpy(ansi, in, max_n * 2 * sizeof(int16_t));
    memcpy(opt, in, max_n * 2 * sizeof(int16_t));
    TEST_ESP_OK(dsps_fft2r_sc16_ansi_(ansi, max_n, dsps_fft_w_table_sc16));
    TEST_ESP_OK(dsps_fft2r_sc16_arp4_(opt, max_n, dsps_fft_w_table_sc16));
    assert_sc16_close(opt, ansi, max_n * 2, "unaligned twiddle");
    TEST_ASSERT_EQUAL_INT16(1234, table[0]);
    TEST_ASSERT_EQUAL_INT16(5678, table[max_n + 1]);

    dsps_fft2r_deinit_sc16();
    free(table);
    free(in);
    free(ansi);
    free(opt);
}

#endif
