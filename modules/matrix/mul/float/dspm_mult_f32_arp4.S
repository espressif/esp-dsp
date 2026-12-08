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

#include "dspm_mult_platform.h"
#if (dspm_mult_f32_arp4_enabled == 1)

    .text
    .align  4
    .global dspm_mult_f32_arp4
    .global .dspm_mult_f32_arp4_body
    .global .dspm_mult_f32_arp4_core
    .type   dspm_mult_f32_arp4,@function

// ---------------------------------------------------------------------------
// C[m][k] = A[m][n] * B[n][k], with row strides Astr/Bstr/Cstr (bytes).
// dspm_mult_f32_arp4:   Astr = 4n, Bstr = 4k, Cstr = 4k
// dspm_mult_ex_f32_arp4 (separate file) jumps into the shared core with
//   Astr = 4(n+A_padd), Bstr = 4(k+B_padd), Cstr = 4(k+C_padd).
//
// The PIE has no floating-point vector ops, so this is a scalar-FPU kernel.
// The old version was one fmadd per MAC with a single accumulator (5
// instr/MAC, fmadd-chain-latency bound at ~6.4 cyc/MAC on the S31). This
// version computes 4x4 output blocks with 16 independent accumulators:
//   per s: 4 flw (B row slice) + 4 flw (A col slice) + 16 fmadd + 5 ptr ops
//   = 29 instr per 16 MACs (~1.81 instr/MAC; the S31 retires ~1 instr/cycle
//   for LSU/FPU mixes). Accumulation order per output is ascending s, exactly
//   like the ANSI loop (well inside TOL_ACCUM).
//
// Edge blocks use OVERLAP instead of masking: when k%4 != 0 the last column
// block is placed at j0 = k-4 (recomputing up to 3 columns with bit-identical
// inputs and order -> idempotent stores), same for rows at i0 = m-4. All
// loads and stores are therefore full-width and in-bounds; no canary risk.
// Paths: m>=4 && k>=4 -> 4x4 blocks; k<4 -> clipped 4-row x 1-col blocks
// (dummy row pointer = row m-1, out-of-range stores suppressed); m<4 && k>=4
// -> single-row x 4-col blocks with column overlap.
// ---------------------------------------------------------------------------

// entry: dspm_mult_f32_arp4(A=a0, B=a1, C=a2, m=a3, n=a4, k=a5)
dspm_mult_f32_arp4:
.dspm_mult_f32_arp4_body:
    slli    a6, a4, 2              // Astr = n*4
    slli    a7, a5, 2              // Bstr = k*4
    mv      t0, a7                 // Cstr = k*4
    j       .dspm_mult_f32_arp4_core

// core entry: a0..a5 = A,B,C,m,n,k ; a6 = Astr, a7 = Bstr, t0 = Cstr (bytes)
.dspm_mult_f32_arp4_core:
    blez    a3, .Lmm_ret0          // m <= 0: nothing to write (ANSI behavior)
    blez    a5, .Lmm_ret0          // k <= 0: likewise
    li      t1, 1
    bne     a5, t1, .Lmm_not_k1
    li      t1, 4
    bne     t0, t1, .Lmm_prologue  // C stride must be packed...
    bne     a7, t1, .Lmm_prologue  // ...and B column contiguous for k1 path
    j       .Lmm_k1_path           // k == 1: slim no-prologue mat-vec path
.Lmm_not_k1:
    // Both sides below 4: the blocked edge path recomputes a 4-wide tile and
    // is slower than one accumulator per output. 3x3 stays on that loop.
    li      t1, 4
    bge     a3, t1, .Lmm_prologue
    bge     a5, t1, .Lmm_prologue
    j       .Lsmall_ours
.Lmm_ret0:
    li      a0, 0                  // ESP_OK
    jalr    x0, ra, 0
.Lmm_prologue:
    addi    sp, sp, -64
    sw      ra, 60(sp)
    sw      s0, 56(sp)
    sw      s1, 52(sp)
    sw      s2, 48(sp)
    sw      s3, 44(sp)
    sw      s4, 40(sp)
    sw      s6, 36(sp)
    sw      s7, 32(sp)
    sw      s8, 28(sp)
    sw      s9, 24(sp)
    sw      s10, 20(sp)
    sw      s11, 16(sp)
    fsw     fs0, 12(sp)
    fsw     fs1, 8(sp)
    fsw     fs2, 4(sp)
    fsw     fs3, 0(sp)

    mv      s0, a6                 // Astr
    mv      s1, a7                 // Bstr
    mv      s2, t0                 // Cstr
    slli    s3, s0, 2              // Astr4 = 4 rows of A, bytes
    slli    s4, s2, 2              // Cstr4 = 4 rows of C, bytes
    slli    a6, a5, 2              // 4k
    add     s6, a1, a6
    addi    s6, s6, -12            // s6 = B + 4k - 12 (col loop bound)
    add     s10, a1, a6            // s10 = B + 4k (col-exact test)
    addi    t6, a6, -16            // t6 = 4k - 16 (overlap block offsets)
    addi    a6, a3, -3
    mul     a6, a6, s0
    add     s7, a0, a6             // s7 = A + (m-3)*Astr (row loop bound)
    mul     a6, a3, s0
    add     s11, a0, a6            // s11 = A + m*Astr (row-exact test)

    li      a6, 4
    blt     a3, a6, .Lmm_small_m
    blt     a5, a6, .Lmm_kc_path
    // fall through: 4x4 blocked path

// ------------------------------------------------------------------ 4x4 ----
    mv      s8, a0                 // arow = A
    mv      s9, a2                 // crow = C
.Lmm_rowloop:
    li      a7, 0                  // j0
.Lmm_colloop_a:
    mv      t0, s8
    add     t1, t0, s0
    add     t2, t1, s0
    add     t3, t2, s0             // ap0..ap3 = arow + {0,1,2,3}*Astr
    slli    t4, a7, 2
    add     t4, a1, t4             // bp = B + 4*j0
    slli    t5, a7, 2
    add     t5, s9, t5             // cp = crow + 4*j0
    jal     ra, .Lk44_body
    addi    a7, a7, 4
    slli    a6, a7, 2
    add     a6, a1, a6             // bp_next = B + 4*j0
    blt     a6, s6, .Lmm_colloop_a // next full block fits (j0 <= k-4)
    beq     a6, s10, .Lmm_coldone_a// j0 == k: columns exact
    add     t4, a1, t6             // overlap column block at j0 = k-4
    add     t5, s9, t6
    mv      t0, s8
    add     t1, t0, s0
    add     t2, t1, s0
    add     t3, t2, s0
    jal     ra, .Lk44_body
.Lmm_coldone_a:
    add     s8, s8, s3             // arow += 4 rows
    add     s9, s9, s4             // crow += 4 rows
    blt     s8, s7, .Lmm_rowloop   // next row block fits (i0 <= m-4)
    beq     s8, s11, .Lmm_ret      // i0 == m: rows exact
    sub     s8, s7, s0             // overlap row block at i0 = m-4
    addi    a6, a3, -4
    mul     a6, a6, s2
    add     s9, a2, a6             // crow = C + (m-4)*Cstr
    li      a7, 0
.Lmm_colloop_b:
    mv      t0, s8
    add     t1, t0, s0
    add     t2, t1, s0
    add     t3, t2, s0
    slli    t4, a7, 2
    add     t4, a1, t4
    slli    t5, a7, 2
    add     t5, s9, t5
    jal     ra, .Lk44_body
    addi    a7, a7, 4
    slli    a6, a7, 2
    add     a6, a1, a6
    blt     a6, s6, .Lmm_colloop_b
    beq     a6, s10, .Lmm_ret
    add     t4, a1, t6
    add     t5, s9, t6
    mv      t0, s8
    add     t1, t0, s0
    add     t2, t1, s0
    add     t3, t2, s0
    jal     ra, .Lk44_body
    j       .Lmm_ret

// 4x4 block kernel. In: t0..t3 = A row starts, t4 = B block start,
// t5 = C block start; a4 = n; s1 = Bstr, s2 = Cstr.
// Clobbers t0-t5, a6, ft0-ft11, fs0-fs3, fa0-fa7.
    .align  4
.Lk44_body:
    flw     fa4, 0(t4)
    flw     fa5, 4(t4)
    flw     fa6, 8(t4)
    flw     fa7, 12(t4)
    flw     fa0, 0(t0)
    flw     fa1, 0(t1)
    flw     fa2, 0(t2)
    flw     fa3, 0(t3)
    add     t4, t4, s1
    addi    t0, t0, 4
    addi    t1, t1, 4
    addi    t2, t2, 4
    addi    t3, t3, 4
    fmul.s  ft0, fa0, fa4          // s = 0: seed the 16 accumulators
    fmul.s  ft1, fa0, fa5
    fmul.s  ft2, fa0, fa6
    fmul.s  ft3, fa0, fa7
    fmul.s  ft4, fa1, fa4
    fmul.s  ft5, fa1, fa5
    fmul.s  ft6, fa1, fa6
    fmul.s  ft7, fa1, fa7
    fmul.s  ft8, fa2, fa4
    fmul.s  ft9, fa2, fa5
    fmul.s  ft10, fa2, fa6
    fmul.s  ft11, fa2, fa7
    fmul.s  fs0, fa3, fa4
    fmul.s  fs1, fa3, fa5
    fmul.s  fs2, fa3, fa6
    fmul.s  fs3, fa3, fa7
    addi    a6, a4, -1
    blez    a6, .Lk44_store        // n == 1: peel only
    esp.lp.setup 0, a6, .Lk44_end
.Lk44_loop:
    flw     fa4, 0(t4)
    flw     fa5, 4(t4)
    flw     fa6, 8(t4)
    flw     fa7, 12(t4)
    flw     fa0, 0(t0)
    flw     fa1, 0(t1)
    flw     fa2, 0(t2)
    flw     fa3, 0(t3)
    add     t4, t4, s1
    addi    t0, t0, 4
    addi    t1, t1, 4
    addi    t2, t2, 4
    addi    t3, t3, 4
    fmadd.s ft0, fa0, fa4, ft0
    fmadd.s ft1, fa0, fa5, ft1
    fmadd.s ft2, fa0, fa6, ft2
    fmadd.s ft3, fa0, fa7, ft3
    fmadd.s ft4, fa1, fa4, ft4
    fmadd.s ft5, fa1, fa5, ft5
    fmadd.s ft6, fa1, fa6, ft6
    fmadd.s ft7, fa1, fa7, ft7
    fmadd.s ft8, fa2, fa4, ft8
    fmadd.s ft9, fa2, fa5, ft9
    fmadd.s ft10, fa2, fa6, ft10
    fmadd.s ft11, fa2, fa7, ft11
    fmadd.s fs0, fa3, fa4, fs0
    fmadd.s fs1, fa3, fa5, fs1
    fmadd.s fs2, fa3, fa6, fs2
.Lk44_end:
    fmadd.s fs3, fa3, fa7, fs3     // 4-byte instruction in the end slot
.Lk44_store:
    fsw     ft0, 0(t5)
    fsw     ft1, 4(t5)
    fsw     ft2, 8(t5)
    fsw     ft3, 12(t5)
    add     t5, t5, s2
    fsw     ft4, 0(t5)
    fsw     ft5, 4(t5)
    fsw     ft6, 8(t5)
    fsw     ft7, 12(t5)
    add     t5, t5, s2
    fsw     ft8, 0(t5)
    fsw     ft9, 4(t5)
    fsw     ft10, 8(t5)
    fsw     ft11, 12(t5)
    add     t5, t5, s2
    fsw     fs0, 0(t5)
    fsw     fs1, 4(t5)
    fsw     fs2, 8(t5)
    fsw     fs3, 12(t5)
    jalr    x0, ra, 0

// ------------------------------------------------- k < 4 (any m >= 1) ----
// 4 clipped rows x 1 column per block; loops over the k columns.
// s4 (Cstr4, unused here) is reused as m-1 for row clipping.
.Lmm_kc_path:
    addi    s4, a3, -1             // mm1 = m - 1
    li      s8, 0                  // j
.Lmm_kc_col:
    slli    t6, s8, 2
    add     t6, a1, t6             // t6 = B + 4*j (column base)
    li      s9, 0                  // i0
.Lmm_kc_rowblk:
    mul     t0, s9, s0
    add     t0, a0, t0             // ap0 = A + i0*Astr (i0 < m always)
    addi    a7, s9, 1
    blt     a7, s4, .Lmm_kc_a1_clipped
    mv      a7, s4
.Lmm_kc_a1_clipped:
    mul     a7, a7, s0
    add     t1, a0, a7             // ap1 = A + min(i0+1, m-1)*Astr
    addi    a7, s9, 2
    blt     a7, s4, .Lmm_kc_a2_clipped
    mv      a7, s4
.Lmm_kc_a2_clipped:
    mul     a7, a7, s0
    add     t2, a0, a7
    addi    a7, s9, 3
    blt     a7, s4, .Lmm_kc_a3_clipped
    mv      a7, s4
.Lmm_kc_a3_clipped:
    mul     a7, a7, s0
    add     t3, a0, a7
    mul     a7, s9, s2
    add     a7, a2, a7
    slli    a6, s8, 2
    add     t5, a7, a6             // cp = C + i0*Cstr + 4*j
    mv      t4, t6                 // bp
    flw     fa4, 0(t4)
    flw     fa0, 0(t0)
    flw     fa1, 0(t1)
    flw     fa2, 0(t2)
    flw     fa3, 0(t3)
    add     t4, t4, s1
    addi    t0, t0, 4
    addi    t1, t1, 4
    addi    t2, t2, 4
    addi    t3, t3, 4
    fmul.s  ft0, fa0, fa4
    fmul.s  ft1, fa1, fa4
    fmul.s  ft2, fa2, fa4
    fmul.s  ft3, fa3, fa4
    addi    a6, a4, -1
    blez    a6, .Lmm_kc_store
    esp.lp.setup 0, a6, .Lmm_kc_end
.Lmm_kc_loop:
    flw     fa4, 0(t4)
    flw     fa0, 0(t0)
    flw     fa1, 0(t1)
    flw     fa2, 0(t2)
    flw     fa3, 0(t3)
    add     t4, t4, s1
    addi    t0, t0, 4
    addi    t1, t1, 4
    addi    t2, t2, 4
    addi    t3, t3, 4
    fmadd.s ft0, fa0, fa4, ft0
    fmadd.s ft1, fa1, fa4, ft1
    fmadd.s ft2, fa2, fa4, ft2
.Lmm_kc_end:
    fmadd.s ft3, fa3, fa4, ft3
.Lmm_kc_store:                     // store rows i0+r only when i0+r < m
    fsw     ft0, 0(t5)
    add     t5, t5, s2
    addi    a7, s9, 1
    bge     a7, a3, .Lmm_kc_s1
    fsw     ft1, 0(t5)
.Lmm_kc_s1:
    add     t5, t5, s2
    addi    a7, s9, 2
    bge     a7, a3, .Lmm_kc_s2
    fsw     ft2, 0(t5)
.Lmm_kc_s2:
    add     t5, t5, s2
    addi    a7, s9, 3
    bge     a7, a3, .Lmm_kc_s3
    fsw     ft3, 0(t5)
.Lmm_kc_s3:
    addi    s9, s9, 4
    blt     s9, a3, .Lmm_kc_rowblk
    addi    s8, s8, 1
    blt     s8, a5, .Lmm_kc_col
    j       .Lmm_ret

// ------------------------------------------------- m < 4, k >= 4 -----------
// One row at a time, 4-column blocks with column overlap.
// s11 (row-exact bound, unused here) is reused as the C row pointer.
.Lmm_small_m:
    li      a6, 4
    bge     a5, a6, .Lmm_kr_path
    j       .Lmm_kc_path
.Lmm_kr_path:
    li      s8, 0                  // i
    mv      s9, a0                 // ap_row = A
    mv      s11, a2                // cp_row = C
.Lmm_kr_row:
    mv      a7, a1                 // bp_block = B
.Lmm_kr_col:
    mv      t0, s9
    mv      t4, a7
    sub     t5, a7, a1
    add     t5, s11, t5            // cp = cp_row + (bp_block - B)
    flw     fa4, 0(t4)
    flw     fa5, 4(t4)
    flw     fa6, 8(t4)
    flw     fa7, 12(t4)
    flw     fa0, 0(t0)
    add     t4, t4, s1
    addi    t0, t0, 4
    fmul.s  ft0, fa0, fa4
    fmul.s  ft1, fa0, fa5
    fmul.s  ft2, fa0, fa6
    fmul.s  ft3, fa0, fa7
    addi    a6, a4, -1
    blez    a6, .Lmm_kr_store_a
    esp.lp.setup 0, a6, .Lmm_kr_end_a
.Lmm_kr_loop_a:
    flw     fa4, 0(t4)
    flw     fa5, 4(t4)
    flw     fa6, 8(t4)
    flw     fa7, 12(t4)
    flw     fa0, 0(t0)
    add     t4, t4, s1
    addi    t0, t0, 4
    fmadd.s ft0, fa0, fa4, ft0
    fmadd.s ft1, fa0, fa5, ft1
    fmadd.s ft2, fa0, fa6, ft2
.Lmm_kr_end_a:
    fmadd.s ft3, fa0, fa7, ft3
.Lmm_kr_store_a:
    fsw     ft0, 0(t5)
    fsw     ft1, 4(t5)
    fsw     ft2, 8(t5)
    fsw     ft3, 12(t5)
    addi    a7, a7, 16
    blt     a7, s6, .Lmm_kr_col    // next full column block fits
    beq     a7, s10, .Lmm_kr_row_done
    add     t4, a1, t6             // overlap column block at j0 = k-4
    sub     t5, t4, a1
    add     t5, s11, t5
    mv      t0, s9
    flw     fa4, 0(t4)
    flw     fa5, 4(t4)
    flw     fa6, 8(t4)
    flw     fa7, 12(t4)
    flw     fa0, 0(t0)
    add     t4, t4, s1
    addi    t0, t0, 4
    fmul.s  ft0, fa0, fa4
    fmul.s  ft1, fa0, fa5
    fmul.s  ft2, fa0, fa6
    fmul.s  ft3, fa0, fa7
    addi    a6, a4, -1
    blez    a6, .Lmm_kr_store_b
    esp.lp.setup 0, a6, .Lmm_kr_end_b
.Lmm_kr_loop_b:
    flw     fa4, 0(t4)
    flw     fa5, 4(t4)
    flw     fa6, 8(t4)
    flw     fa7, 12(t4)
    flw     fa0, 0(t0)
    add     t4, t4, s1
    addi    t0, t0, 4
    fmadd.s ft0, fa0, fa4, ft0
    fmadd.s ft1, fa0, fa5, ft1
    fmadd.s ft2, fa0, fa6, ft2
.Lmm_kr_end_b:
    fmadd.s ft3, fa0, fa7, ft3
.Lmm_kr_store_b:
    fsw     ft0, 0(t5)
    fsw     ft1, 4(t5)
    fsw     ft2, 8(t5)
    fsw     ft3, 12(t5)
.Lmm_kr_row_done:
    add     s9, s9, s0             // next A row
    add     s11, s11, s2           // next C row
    addi    s8, s8, 1
    blt     s8, a3, .Lmm_kr_row
    j       .Lmm_ret

// ------------------------------------------------- k == 1, C packed --------
// Mat-vec: C[i] = dot(A row i, B column), any m >= 1, n >= 1. Caller-saved
// regs only (no prologue). 4 clipped rows per block, one fmadd chain per row.
// a0=A, a1=B, a2=C, a3=m, a4=n, a6=Astr(bytes). C stride is 4 (checked above).
.Lmm_k1_path:
    addi    a5, a3, -1             // m-1 (for clipping)
    li      t6, 0                  // i0
.Lmm_k1_blk:
    mul     t0, t6, a6
    add     t0, a0, t0             // ap0 = A + i0*Astr (i0 < m always)
    addi    a7, t6, 4
    blt     a3, a7, .Lmm_k1_clip   // fewer than 4 rows left
    add     t1, t0, a6
    add     t2, t1, a6
    add     t3, t2, a6
    j       .Lmm_k1_go
.Lmm_k1_clip:
    addi    a7, t6, 1
    blt     a7, a5, .Lmm_k1_a1_clipped
    mv      a7, a5
.Lmm_k1_a1_clipped:
    mul     a7, a7, a6
    add     t1, a0, a7             // ap1 = A + min(i0+1, m-1)*Astr
    addi    a7, t6, 2
    blt     a7, a5, .Lmm_k1_a2_clipped
    mv      a7, a5
.Lmm_k1_a2_clipped:
    mul     a7, a7, a6
    add     t2, a0, a7
    addi    a7, t6, 3
    blt     a7, a5, .Lmm_k1_a3_clipped
    mv      a7, a5
.Lmm_k1_a3_clipped:
    mul     a7, a7, a6
    add     t3, a0, a7
.Lmm_k1_go:
    mv      t4, a1                 // bp = B
    slli    t5, t6, 2
    add     t5, a2, t5             // cp = C + 4*i0
    flw     fa4, 0(t4)
    flw     fa0, 0(t0)
    flw     fa1, 0(t1)
    flw     fa2, 0(t2)
    flw     fa3, 0(t3)
    addi    t4, t4, 4              // B column is contiguous (Bstr == 4)
    addi    t0, t0, 4
    addi    t1, t1, 4
    addi    t2, t2, 4
    addi    t3, t3, 4
    fmul.s  ft0, fa0, fa4
    fmul.s  ft1, fa1, fa4
    fmul.s  ft2, fa2, fa4
    fmul.s  ft3, fa3, fa4
    addi    a7, a4, -1
    blez    a7, .Lmm_k1_store
    esp.lp.setup 0, a7, .Lmm_k1_end
.Lmm_k1_loop:
    flw     fa4, 0(t4)
    flw     fa0, 0(t0)
    flw     fa1, 0(t1)
    flw     fa2, 0(t2)
    flw     fa3, 0(t3)
    addi    t4, t4, 4
    addi    t0, t0, 4
    addi    t1, t1, 4
    addi    t2, t2, 4
    addi    t3, t3, 4
    fmadd.s ft0, fa0, fa4, ft0
    fmadd.s ft1, fa1, fa4, ft1
    fmadd.s ft2, fa2, fa4, ft2
.Lmm_k1_end:
    fmadd.s ft3, fa3, fa4, ft3
.Lmm_k1_store:                     // rows are consecutive floats (Cstr == 4)
    addi    a7, t6, 4
    blt     a3, a7, .Lmm_k1_store_clip
    fsw     ft0, 0(t5)
    fsw     ft1, 4(t5)
    fsw     ft2, 8(t5)
    fsw     ft3, 12(t5)
    j       .Lmm_k1_next
.Lmm_k1_store_clip:
    fsw     ft0, 0(t5)
    addi    a7, t6, 1
    bge     a7, a3, .Lmm_k1_next
    fsw     ft1, 4(t5)
    addi    a7, t6, 2
    bge     a7, a3, .Lmm_k1_next
    fsw     ft2, 8(t5)
    addi    a7, t6, 3
    bge     a7, a3, .Lmm_k1_next
    fsw     ft3, 12(t5)
.Lmm_k1_next:
    addi    t6, t6, 4
    blt     t6, a3, .Lmm_k1_blk
    li      a0, 0                  // ESP_OK
    jalr    x0, ra, 0

// ------------------------------------------------------------------ epilogue
.Lmm_ret:
    lw      ra, 60(sp)
    lw      s0, 56(sp)
    lw      s1, 52(sp)
    lw      s2, 48(sp)
    lw      s3, 44(sp)
    lw      s4, 40(sp)
    lw      s6, 36(sp)
    lw      s7, 32(sp)
    lw      s8, 28(sp)
    lw      s9, 24(sp)
    lw      s10, 20(sp)
    lw      s11, 16(sp)
    flw     fs0, 12(sp)
    flw     fs1, 8(sp)
    flw     fs2, 4(sp)
    flw     fs3, 0(sp)
    addi    sp, sp, 64
    li      a0, 0                  // ESP_OK
    jalr    x0, ra, 0

// m < 4 and k < 4, k != 1. One output element per accumulator.
// a0=A, a1=B, a2=C, a3=m, a4=n, a5=k, a6=n*4, a7=k*4.
.Lsmall_ours:
    mv      t5, a7
    li      t0, 4
    li      a7, 0
.Lsmall_row:
    li      t1, 0
.Lsmall_col:
    mv      t2, a0
    slli    t3, t1, 2
    add     t3, a1, t3
    fmv.w.x fa2, zero
    esp.lp.setup 0, a4, .Lsmall_mac_end
        flw     fa0, 0(t2)
        add     t2, t2, t0
        flw     fa1, 0(t3)
        fmadd.s fa2, fa1, fa0, fa2
.Lsmall_mac_end:
        add     t3, t3, t5
    fsw     fa2, 0(a2)
    addi    a2, a2, 4
    addi    t1, t1, 1
    blt     t1, a5, .Lsmall_col
    add     a0, a0, a6
    addi    a7, a7, 1
    blt     a7, a3, .Lsmall_row
    li      a0, 0
    jalr    x0, ra, 0

#endif // dspm_mult_f32_arp4_enabled
