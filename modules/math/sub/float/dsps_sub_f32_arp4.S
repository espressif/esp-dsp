/*
 * SPDX-FileCopyrightText: 2026 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include "dsps_sub_platform.h"
#if (dsps_sub_f32_arp4_enabled == 1)
#include "dsp_err_codes.h"

    .text
    .align  4
    .global dsps_sub_f32_arp4
    .type   dsps_sub_f32_arp4,@function

// esp_err_t dsps_sub_f32_arp4(const float *input1, const float *input2,
//     float *output, int len, int step1, int step2, int step_out)
dsps_sub_f32_arp4:
    beqz    a0, .Lerr
    beqz    a1, .Lerr
    beqz    a2, .Lerr
    blez    a3, .Lok

    li      t2, 1
    bne     a4, t2, .Lstrided
    bne     a5, t2, .Lstrided
    bne     a6, t2, .Lstrided

    andi    t1, a3, 7
    srli    t0, a3, 3
    beqz    t0, .Ltail

    esp.lp.setup    0, t0, .Lvend
        flw     fa0, 0(a0)
        flw     fa1, 0(a1)
        flw     fa2, 4(a0)
        flw     fa3, 4(a1)
        flw     fa4, 8(a0)
        flw     fa5, 8(a1)
        flw     fa6, 12(a0)
        flw     fa7, 12(a1)
        fsub.s  ft0, fa0, fa1
        fsub.s  ft1, fa2, fa3
        fsub.s  ft2, fa4, fa5
        fsub.s  ft3, fa6, fa7
        flw     fa0, 16(a0)
        flw     fa1, 16(a1)
        flw     fa2, 20(a0)
        flw     fa3, 20(a1)
        flw     fa4, 24(a0)
        flw     fa5, 24(a1)
        flw     fa6, 28(a0)
        flw     fa7, 28(a1)
        fsub.s  ft4, fa0, fa1
        fsub.s  ft5, fa2, fa3
        fsub.s  ft6, fa4, fa5
        fsub.s  ft7, fa6, fa7
        fsw     ft0, 0(a2)
        fsw     ft1, 4(a2)
        fsw     ft2, 8(a2)
        fsw     ft3, 12(a2)
        fsw     ft4, 16(a2)
        fsw     ft5, 20(a2)
        fsw     ft6, 24(a2)
        fsw     ft7, 28(a2)
        addi    a0, a0, 32
        addi    a1, a1, 32
.Lvend:
        addi    a2, a2, 32

.Ltail:
    beqz    t1, .Lok
    esp.lp.setup    0, t1, .Ltend
        flw     fa0, 0(a0)
        flw     fa1, 0(a1)
        fsub.s  fa2, fa0, fa1
        fsw     fa2, 0(a2)
        addi    a0, a0, 4
        addi    a1, a1, 4
.Ltend:
        addi    a2, a2, 4
    j       .Lok

.Lstrided:
    slli    a4, a4, 2
    slli    a5, a5, 2
    slli    a6, a6, 2
    andi    t1, a3, 1
    srli    t0, a3, 1
    beqz    t0, .Lstail

    esp.lp.setup    0, t0, .Lsend
        flw     fa0, 0(a0)
        flw     fa1, 0(a1)
        add     a0, a0, a4
        add     a1, a1, a5
        flw     fa2, 0(a0)
        flw     fa3, 0(a1)
        fsub.s  ft0, fa0, fa1
        fsub.s  ft1, fa2, fa3
        fsw     ft0, 0(a2)
        add     a0, a0, a4
        add     a1, a1, a5
        add     a2, a2, a6
        fsw     ft1, 0(a2)
.Lsend:
        add     a2, a2, a6

.Lstail:
    beqz    t1, .Lok
    flw     fa0, 0(a0)
    flw     fa1, 0(a1)
    fsub.s  fa2, fa0, fa1
    fsw     fa2, 0(a2)

.Lok:
    li      a0, 0
    ret

.Lerr:
    li      a0, ESP_ERR_DSP_PARAM_OUTOFRANGE
    ret

#endif
