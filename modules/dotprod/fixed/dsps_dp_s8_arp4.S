/*
 * SPDX-FileCopyrightText: 2026 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include "dsps_dotprod_platform.h"
#if (dsps_dp_s8_arp4_enabled == 1)
#include "dsp_err_codes.h"

    .text
    .align  4
    .global dsps_dp_s8_arp4
    .type   dsps_dp_s8_arp4,@function

// esp_err_t dsps_dp_s8_arp4(const int8_t *src1, const int8_t *src2, int32_t *dest, int len);
dsps_dp_s8_arp4:
    andi    t4, a3, 15
    srli    t3, a3, 4

    esp.movx.r.cfg  t6
    ori             t6, t6, 2
    esp.movx.w.cfg  t6

    li      a4, 0
    beqz    t3, .Ltail

    esp.zero.xacc
    addi    t3, t3, -1
    esp.vld.128.ip      q0, a0, 16
    esp.vld.128.ip      q1, a1, 16
    beqz    t3, .Llast
    esp.lp.setup    0, t3, .Lvend
        esp.vmulas.s8.xacc.ld.ip q0, a0, 16, q0, q1
.Lvend:
        esp.vld.128.ip      q1, a1, 16
.Llast:
    esp.vmulas.s8.xacc  q0, q1

    li      a5, 0
    esp.srs.s.xacc  a4, a5

.Ltail:
    beqz    t4, .Lstore
.Ltloop:
    lb      t3, 0(a0)
    lb      t5, 0(a1)
    mul     t3, t3, t5
    add     a4, a4, t3
    addi    a0, a0, 1
    addi    a1, a1, 1
    addi    t4, t4, -1
    bnez    t4, .Ltloop

.Lstore:
    sw      a4, 0(a2)
    li      a0, 0
    ret

#endif
