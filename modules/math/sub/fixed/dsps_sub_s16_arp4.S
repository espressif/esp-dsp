/*
 * SPDX-FileCopyrightText: 2026 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include "dsps_sub_platform.h"
#if (dsps_sub_s16_arp4_enabled == 1)
#include "dsp_err_codes.h"

    .text
    .align  4
    .global dsps_sub_s16_arp4
    .global dsps_sub_s16_ansi
    .type   dsps_sub_s16_arp4,@function

// esp_err_t dsps_sub_s16_arp4(const int16_t *input1, const int16_t *input2,
//     int16_t *output, int len, int step1, int step2, int step_out, int shift)
dsps_sub_s16_arp4:
    beqz    a0, .Lsub_err
    beqz    a1, .Lsub_err
    beqz    a2, .Lsub_err

    li      t3, 1
    bne     a4, t3, .Lsub_ansi
    bne     a5, t3, .Lsub_ansi
    bne     a6, t3, .Lsub_ansi

    andi    t4, a3, 7
    srli    t3, a3, 3
    mv      a3, a7

    addi    sp, sp, -16
    li      t5, 1
    sh      t5, 0(sp)
    mv      t5, sp
    esp.vldbc.16.ip q7, t5, 0
    addi    sp, sp, 16

    esp.movx.r.cfg  t6
    ori             t6, t6, 2
    esp.movx.w.cfg  t6
    esp.movx.w.sar  a3

    beqz    t3, .Lsub_tail
    addi    t3, t3, -1
    esp.vld.128.ip  q0, a0, 16
    esp.vld.128.ip  q1, a1, 16
    beqz    t3, .Lsub_last
    .option push
    .option norvc
    esp.lp.setup    0, t3, .Lsub_vend
        esp.vsub.s16.ld.incp  q1, a1, q2, q0, q1
        esp.vmul.s16.ld.incp  q0, a0, q3, q2, q7
.Lsub_vend:
        esp.vst.128.ip        q3, a2, 16
    .option pop
.Lsub_last:
    esp.vsub.s16    q2, q0, q1
    esp.vmul.s16    q3, q2, q7
    esp.vst.128.ip  q3, a2, 16

.Lsub_tail:
    beqz    t4, .Lsub_ok
.Lsub_tloop:
    lh      t3, 0(a0)
    lh      t5, 0(a1)
    sub     t3, t3, t5
    sra     t3, t3, a3
    sh      t3, 0(a2)
    addi    a0, a0, 2
    addi    a1, a1, 2
    addi    a2, a2, 2
    addi    t4, t4, -1
    bnez    t4, .Lsub_tloop

.Lsub_ok:
    li      a0, 0
    ret

.Lsub_err:
    li      a0, ESP_ERR_DSP_PARAM_OUTOFRANGE
    ret

.Lsub_ansi:
    j       dsps_sub_s16_ansi

#endif
