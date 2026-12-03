// Copyright 2018-2020 Espressif Systems (Shanghai) PTE LTD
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

#include "dsps_fir.h"
#include <stdlib.h>

#if (dsps_fir_f32_arp4_enabled == 1)

/*
 * dsps_fir_f32_ansi walks the circular delay line once per output sample:
 * two loads and one FMA per tap, all feeding a single serial FP accumulator,
 * which costs ~7.5 cycles per MAC on the S31.
 *
 * Written out, the filter is a plain correlation
 *
 *      y[i] = sum_{j<N} coeffs[j] * S[i + j],
 *
 * where S is the concatenation of the N-1 stored history samples (oldest
 * first) and the input block -- coeffs[0] hits the oldest sample, which is
 * what the ring-buffer walk in the ANSI code does.
 *
 * That form is blocked over eight adjacent output lags exactly like
 * dsps_conv_f32_arp4: eight lags share one shifted signal window, so a single
 * signal load feeds eight FMAs, and the eight accumulators are independent
 * chains that hide the FMA latency.  24 loads + 96 FMAs per 96 MACs.
 *
 * Outputs from N-1 on need no history at all -- their whole window lies in
 * `input` -- so only the first N-1 outputs go through a small merged
 * scratch buffer; the bulk of the block reads `input` directly.
 */

/* Keep the optimized implementation bounded; its temporary buffer is
 * allocated from the heap so large filters do not overflow a task stack. */
#define FIR_ARP4_MAX_N  256

/* sum_{j<L} x[j] * y[j] */
static float dot_ff(const float *x, const float *y, int L)
{
    float a0 = 0, a1 = 0, a2 = 0, a3 = 0;
    int j = 0;
    for (; j + 4 <= L; j += 4) {
        a0 += x[j + 0] * y[j + 0];
        a1 += x[j + 1] * y[j + 1];
        a2 += x[j + 2] * y[j + 2];
        a3 += x[j + 3] * y[j + 3];
    }
    for (; j < L; j++) {
        a0 += x[j] * y[j];
    }
    return (a0 + a1) + (a2 + a3);
}

/*
 * out[l] = sum_{m<L} s[l + m] * k[m] for l = 0..3.
 * Reads s[0 .. L+2] and k[0 .. L-1].
 */
static inline __attribute__((always_inline)) void
corr4_ff(const float *s, const float *k, int L, float *out)
{
    float a0 = 0, a1 = 0, a2 = 0, a3 = 0;
    int m = 0;
    if (L >= 4) {
        float s0 = s[0], s1 = s[1], s2 = s[2];
        for (; m + 4 <= L; m += 4) {
            float k0 = k[m + 0];
            float k1 = k[m + 1];
            float k2 = k[m + 2];
            float k3 = k[m + 3];
            float s3 = s[m + 3], s4 = s[m + 4];
            float s5 = s[m + 5], s6 = s[m + 6];
            a0 += s0 * k0;  a1 += s1 * k0;
            a2 += s2 * k0;  a3 += s3 * k0;
            a0 += s1 * k1;  a1 += s2 * k1;
            a2 += s3 * k1;  a3 += s4 * k1;
            a0 += s2 * k2;  a1 += s3 * k2;
            a2 += s4 * k2;  a3 += s5 * k2;
            a0 += s3 * k3;  a1 += s4 * k3;
            a2 += s5 * k3;  a3 += s6 * k3;
            s0 = s4; s1 = s5; s2 = s6;
        }
    }
    for (; m < L; m++) {
        float kk = k[m];
        a0 += s[m + 0] * kk;  a1 += s[m + 1] * kk;
        a2 += s[m + 2] * kk;  a3 += s[m + 3] * kk;
    }
    out[0] = a0; out[1] = a1; out[2] = a2; out[3] = a3;
}

/*
 * out[l] = sum_{m<L} s[l + m] * k[m] for l = 0..7.
 * The signal window rotates through twelve registers so that a twelve-step
 * block needs no register copies.  Reads s[0 .. L+6] and k[0 .. L-1].
 */
static inline __attribute__((always_inline)) void
corr8_ff(const float *s, const float *k, int L, float *out)
{
    float a0 = 0, a1 = 0, a2 = 0, a3 = 0, a4 = 0, a5 = 0, a6 = 0, a7 = 0;
    int m = 0;
    if (L >= 12) {
        float v0 = s[0], v1 = s[1], v2 = s[2], v3 = s[3], v4 = s[4];
        float v5 = s[5], v6 = s[6];
        float v7, v8, v9, v10, v11;
        for (; m + 12 <= L; m += 12) {
            v7 = s[m + 7];
            {
                float kk = k[m + 0];
                a0 += v0 * kk;  a1 += v1 * kk;  a2 += v2 * kk;  a3 += v3 * kk;
                a4 += v4 * kk;  a5 += v5 * kk;  a6 += v6 * kk;  a7 += v7 * kk;
            }
            v8 = s[m + 8];
            {
                float kk = k[m + 1];
                a0 += v1 * kk;  a1 += v2 * kk;  a2 += v3 * kk;  a3 += v4 * kk;
                a4 += v5 * kk;  a5 += v6 * kk;  a6 += v7 * kk;  a7 += v8 * kk;
            }
            v9 = s[m + 9];
            {
                float kk = k[m + 2];
                a0 += v2 * kk;  a1 += v3 * kk;  a2 += v4 * kk;  a3 += v5 * kk;
                a4 += v6 * kk;  a5 += v7 * kk;  a6 += v8 * kk;  a7 += v9 * kk;
            }
            v10 = s[m + 10];
            {
                float kk = k[m + 3];
                a0 += v3 * kk;  a1 += v4 * kk;  a2 += v5 * kk;  a3 += v6 * kk;
                a4 += v7 * kk;  a5 += v8 * kk;  a6 += v9 * kk;  a7 += v10 * kk;
            }
            v11 = s[m + 11];
            {
                float kk = k[m + 4];
                a0 += v4 * kk;  a1 += v5 * kk;  a2 += v6 * kk;  a3 += v7 * kk;
                a4 += v8 * kk;  a5 += v9 * kk;  a6 += v10 * kk;  a7 += v11 * kk;
            }
            v0 = s[m + 12];
            {
                float kk = k[m + 5];
                a0 += v5 * kk;  a1 += v6 * kk;  a2 += v7 * kk;  a3 += v8 * kk;
                a4 += v9 * kk;  a5 += v10 * kk;  a6 += v11 * kk;  a7 += v0 * kk;
            }
            v1 = s[m + 13];
            {
                float kk = k[m + 6];
                a0 += v6 * kk;  a1 += v7 * kk;  a2 += v8 * kk;  a3 += v9 * kk;
                a4 += v10 * kk;  a5 += v11 * kk;  a6 += v0 * kk;  a7 += v1 * kk;
            }
            v2 = s[m + 14];
            {
                float kk = k[m + 7];
                a0 += v7 * kk;  a1 += v8 * kk;  a2 += v9 * kk;  a3 += v10 * kk;
                a4 += v11 * kk;  a5 += v0 * kk;  a6 += v1 * kk;  a7 += v2 * kk;
            }
            v3 = s[m + 15];
            {
                float kk = k[m + 8];
                a0 += v8 * kk;  a1 += v9 * kk;  a2 += v10 * kk;  a3 += v11 * kk;
                a4 += v0 * kk;  a5 += v1 * kk;  a6 += v2 * kk;  a7 += v3 * kk;
            }
            v4 = s[m + 16];
            {
                float kk = k[m + 9];
                a0 += v9 * kk;  a1 += v10 * kk;  a2 += v11 * kk;  a3 += v0 * kk;
                a4 += v1 * kk;  a5 += v2 * kk;  a6 += v3 * kk;  a7 += v4 * kk;
            }
            v5 = s[m + 17];
            {
                float kk = k[m + 10];
                a0 += v10 * kk;  a1 += v11 * kk;  a2 += v0 * kk;  a3 += v1 * kk;
                a4 += v2 * kk;  a5 += v3 * kk;  a6 += v4 * kk;  a7 += v5 * kk;
            }
            v6 = s[m + 18];
            {
                float kk = k[m + 11];
                a0 += v11 * kk;  a1 += v0 * kk;  a2 += v1 * kk;  a3 += v2 * kk;
                a4 += v3 * kk;  a5 += v4 * kk;  a6 += v5 * kk;  a7 += v6 * kk;
            }
        }
    }
    for (; m < L; m++) {
        float kk = k[m];
        a0 += s[m + 0] * kk;  a1 += s[m + 1] * kk;  a2 += s[m + 2] * kk;  a3 += s[m + 3] * kk;
        a4 += s[m + 4] * kk;  a5 += s[m + 5] * kk;  a6 += s[m + 6] * kk;  a7 += s[m + 7] * kk;
    }
    out[0] = a0; out[1] = a1; out[2] = a2; out[3] = a3;
    out[4] = a4; out[5] = a5; out[6] = a6; out[7] = a7;
}

/* out[b] = sum_{j<N} s[b + j] * c[j], b = 0..nout-1.  Reads s[0 .. nout+N-2]. */
static void __attribute__((noinline))
fir_corr_run(const float *s, const float *c, int N, float *out, int nout)
{
    int b = 0;
    for (; b + 8 <= nout; b += 8) {
        corr8_ff(s + b, c, N, out + b);
    }
    for (; b + 4 <= nout; b += 4) {
        corr4_ff(s + b, c, N, out + b);
    }
    for (; b < nout; b++) {
        out[b] = dot_ff(s + b, c, N);
    }
}

esp_err_t dsps_fir_f32_arp4(fir_f32_t *fir, const float *input, float *output, int len)
{
    if (len <= 0) {
        return ESP_OK;
    }

    const int N = fir->N;
    /* Small filters are call-overhead bound and huge ones would need too much
     * stack for the merged scratch; an overlapping output buffer would break
     * the read-ahead of the blocked kernel. */
    if (N < 4 || N > FIR_ARP4_MAX_N ||
            (output < input + len && input < output + len)) {
        return dsps_fir_f32_ansi(fir, input, output, len);
    }

    float *delay = fir->delay;
    const float *coeffs = fir->coeffs;
    const int p0 = fir->pos;
    const int hist = N - 1;
    const int head = (len < hist) ? len : hist;

    /* scratch = [ N-1 history samples, oldest first | first `head` inputs ] */
    float *scratch = malloc((size_t)(hist + head) * sizeof(float));
    if (scratch == NULL) {
        return dsps_fir_f32_ansi(fir, input, output, len);
    }
    int r = p0 + 1;
    if (r >= N) {
        r = 0;
    }
    for (int k = 0; k < hist; k++) {
        scratch[k] = delay[r];
        if (++r == N) {
            r = 0;
        }
    }
    for (int k = 0; k < head; k++) {
        scratch[hist + k] = input[k];
    }

    fir_corr_run(scratch, coeffs, N, output, head);
    if (len > hist) {
        fir_corr_run(input, coeffs, N, output + hist, len - hist);
    }

    /* Leave the ring in exactly the state the ANSI version would: the last N
     * samples of the stream, oldest at the new position. */
    int pos = (p0 + len) % N;
    fir->pos = pos;
    int w = pos;
    for (int k = 0; k < N; k++) {
        const int t = len - 1 + k;
        delay[w] = (t < hist) ? scratch[t] : input[t - hist];
        if (++w == N) {
            w = 0;
        }
    }
    free(scratch);
    return ESP_OK;
}
#endif // dsps_fir_f32_arp4_enabled
