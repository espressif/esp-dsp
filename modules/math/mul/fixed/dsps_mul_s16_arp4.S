/*
 * SPDX-FileCopyrightText: 2026 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include "dsps_mul_platform.h"
#if (dsps_mul_s16_arp4_enabled == 1)
#include "dsp_err_codes.h"

    .text
    .align  4
    .global dsps_mul_s16_arp4
    .global dsps_mul_s16_ansi
    .type   dsps_mul_s16_arp4,@function

// esp_err_t dsps_mul_s16_arp4(const int16_t *input1, const int16_t *input2,
//     int16_t *output, int len, int step1, int step2, int step_out, int shift)
dsps_mul_s16_arp4:
    beqz    a0, .Lmul_err
    beqz    a1, .Lmul_err
    beqz    a2, .Lmul_err

    li      t3, 1
    bne     a4, t3, .Lmul_ansi
    bne     a5, t3, .Lmul_ansi
    bne     a6, t3, .Lmul_ansi

    andi    t4, a3, 7
    srli    t3, a3, 3
    mv      a3, a7

    esp.movx.r.cfg  t6
    ori             t6, t6, 2
    esp.movx.w.cfg  t6
    esp.movx.w.sar  a3

    beqz    t3, .Lmul_tail
    addi    t3, t3, -1
    esp.vld.128.ip  q0, a0, 16
    esp.vld.128.ip  q1, a1, 16
    beqz    t3, .Lmul_last
    .option push
    .option norvc
    esp.lp.setup    0, t3, .Lmul_vend
        esp.vmul.s16.ld.incp  q0, a0, q2, q0, q1
        esp.vld.128.ip        q1, a1, 16
.Lmul_vend:
        esp.vst.128.ip        q2, a2, 16
    .option pop
.Lmul_last:
    esp.vmul.s16    q2, q0, q1
    esp.vst.128.ip  q2, a2, 16

.Lmul_tail:
    beqz    t4, .Lmul_ok
.Lmul_tloop:
    lh      t3, 0(a0)
    lh      t5, 0(a1)
    mul     t3, t3, t5
    sra     t3, t3, a3
    sh      t3, 0(a2)
    addi    a0, a0, 2
    addi    a1, a1, 2
    addi    a2, a2, 2
    addi    t4, t4, -1
    bnez    t4, .Lmul_tloop

.Lmul_ok:
    li      a0, 0
    ret

.Lmul_err:
    li      a0, ESP_ERR_DSP_PARAM_OUTOFRANGE
    ret

.Lmul_ansi:
    j       dsps_mul_s16_ansi

#endif
