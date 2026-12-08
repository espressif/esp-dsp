/*
 * SPDX-FileCopyrightText: 2026 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include "dsps_mulc_platform.h"
#if (dsps_mulc_s16_arp4_enabled == 1)
#include "dsp_err_codes.h"

    .text
    .align  4
    .global dsps_mulc_s16_arp4
    .global dsps_mulc_s16_ansi
    .type   dsps_mulc_s16_arp4,@function

// esp_err_t dsps_mulc_s16_arp4(const int16_t *input, int16_t *output, int len,
//     int16_t C, int step_in, int step_out)
dsps_mulc_s16_arp4:
    beqz    a0, .Lmulc_err
    beqz    a1, .Lmulc_err

    li      t3, 1
    bne     a4, t3, .Lmulc_ansi
    bne     a5, t3, .Lmulc_ansi

    addi    sp, sp, -16
    sh      a3, 0(sp)
    mv      t5, sp
    esp.vldbc.16.ip q1, t5, 0
    addi    sp, sp, 16

    andi    t4, a2, 7
    srli    t3, a2, 3
    mv      a4, a3
    li      a3, 15

    esp.movx.r.cfg  t6
    ori             t6, t6, 2
    esp.movx.w.cfg  t6
    esp.movx.w.sar  a3

    beqz    t3, .Lmulc_tail
    // One block is done outside the loop, so the pipelined load never
    // reads past the last sample.
    addi    t3, t3, -1
    esp.vld.128.ip  q0, a0, 16
    beqz    t3, .Lmulc_last
    .option push
    .option norvc
    esp.lp.setup    0, t3, .Lmulc_vend
        esp.vmul.s16.ld.incp  q0, a0, q2, q0, q1
.Lmulc_vend:
        esp.vst.128.ip        q2, a1, 16
    .option pop
.Lmulc_last:
    esp.vmul.s16    q2, q0, q1
    esp.vst.128.ip  q2, a1, 16

.Lmulc_tail:
    beqz    t4, .Lmulc_ok
.Lmulc_tloop:
    lh      t3, 0(a0)
    mul     t3, t3, a4
    srai    t3, t3, 15
    sh      t3, 0(a1)
    addi    a0, a0, 2
    addi    a1, a1, 2
    addi    t4, t4, -1
    bnez    t4, .Lmulc_tloop

.Lmulc_ok:
    li      a0, 0
    ret

.Lmulc_err:
    li      a0, ESP_ERR_DSP_PARAM_OUTOFRANGE
    ret

.Lmulc_ansi:
    j       dsps_mulc_s16_ansi

#endif
