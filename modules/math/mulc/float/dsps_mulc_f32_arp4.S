/*
 * SPDX-FileCopyrightText: 2026 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include "dsps_mulc_platform.h"
#if (dsps_mulc_f32_arp4_enabled == 1)
#include "dsp_err_codes.h"

    .text
    .align  4
    .global dsps_mulc_f32_arp4
    .type   dsps_mulc_f32_arp4,@function

// esp_err_t dsps_mulc_f32_arp4(const float *input, float *output, int len,
//     float C, int step_in, int step_out)
dsps_mulc_f32_arp4:
    beqz    a0, .Lerr
    beqz    a1, .Lerr
    blez    a2, .Lok

    li      t2, 1
    bne     a3, t2, .Lstrided
    bne     a4, t2, .Lstrided

    andi    t1, a2, 7
    srli    t0, a2, 3
    beqz    t0, .Ltail

    esp.lp.setup    0, t0, .Lvend
        flw     fa1, 0(a0)
        flw     fa2, 4(a0)
        flw     fa3, 8(a0)
        flw     fa4, 12(a0)
        flw     fa5, 16(a0)
        flw     fa6, 20(a0)
        flw     fa7, 24(a0)
        flw     ft0, 28(a0)
        fmul.s  ft1, fa1, fa0
        fmul.s  ft2, fa2, fa0
        fmul.s  ft3, fa3, fa0
        fmul.s  ft4, fa4, fa0
        fmul.s  ft5, fa5, fa0
        fmul.s  ft6, fa6, fa0
        fmul.s  ft7, fa7, fa0
        fmul.s  ft8, ft0, fa0
        fsw     ft1, 0(a1)
        fsw     ft2, 4(a1)
        fsw     ft3, 8(a1)
        fsw     ft4, 12(a1)
        fsw     ft5, 16(a1)
        fsw     ft6, 20(a1)
        fsw     ft7, 24(a1)
        fsw     ft8, 28(a1)
        addi    a0, a0, 32
.Lvend:
        addi    a1, a1, 32

.Ltail:
    beqz    t1, .Lok
    esp.lp.setup    0, t1, .Ltend
        flw     fa1, 0(a0)
        fmul.s  fa2, fa1, fa0
        fsw     fa2, 0(a1)
        addi    a0, a0, 4
.Ltend:
        addi    a1, a1, 4
    j       .Lok

.Lstrided:
    slli    a3, a3, 2
    slli    a4, a4, 2
    andi    t1, a2, 1
    srli    t0, a2, 1
    beqz    t0, .Lstail

    esp.lp.setup    0, t0, .Lsend
        flw     fa1, 0(a0)
        add     a0, a0, a3
        flw     fa2, 0(a0)
        fmul.s  ft0, fa1, fa0
        fmul.s  ft1, fa2, fa0
        fsw     ft0, 0(a1)
        add     a0, a0, a3
        add     a1, a1, a4
        fsw     ft1, 0(a1)
.Lsend:
        add     a1, a1, a4

.Lstail:
    beqz    t1, .Lok
    flw     fa1, 0(a0)
    fmul.s  fa2, fa1, fa0
    fsw     fa2, 0(a1)

.Lok:
    li      a0, 0
    ret

.Lerr:
    li      a0, ESP_ERR_DSP_PARAM_OUTOFRANGE
    ret

#endif
