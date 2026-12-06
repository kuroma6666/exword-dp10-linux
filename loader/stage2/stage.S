/* SPDX-License-Identifier: MIT */
/* ステージ 2: ブートプロトコルの引き継ぎの本体(docs/linux/linux-boot-protocol.md 4.2 節)。
   入口: r4 = bootinfo の P1 アドレス、r5 = ペイロードの P1 エントリ。呼び出し元へは戻らない。
   前提: SR.MD = 1、SR.IMASK = 15(ローダが設定済み)、ペイロード領域は ocbp で追い出し済みで P2 から書込み済み。 */
#include <dp10/addrs.h>

    .set DMAC_CHANNELS, 6
    .set DMAC_CHCR_DE_CLEAR_MASK, -2   /* CHCR の bit0(DE)以外を残す */
    .set INTC_IMR_COUNT, 13
    .set INTC_IMR_STRIDE, 4
    .set MASK_ALL_SOURCES, -1
    .set TIMER_CHANNELS, 6
    .set TIMER_STRIDE, 0x20
    .set TIMER_INT_OFFSET, 0xC
    .set TIMER_CTRL_OFFSET, 0
    .set MMUCR_AT, 0x1
    .set MMUCR_TI, 0x4
    .set MMUCR_SYNC_NOPS, 8

    .text
    .global _stage
_stage:
stage_block_interrupts_and_exceptions:
    mov.l   .Lsr_blocked, r0
    ldc     r0, sr
stage_use_dummy_vectors:
    mov.l   .Lvbr, r0
    ldc     r0, vbr
stage_halt_dmac:
    mov.l   .Ldmaor, r1
    mov     #0, r0
    mov.w   r0, @r1
    mova    .Ldmatab, r0     /* 表のアドレス(mov.l だと表の先頭の値を読んでしまう) */
    mov     r0, r2
    mov     #DMAC_CHANNELS, r3
    mov     #DMAC_CHCR_DE_CLEAR_MASK, r6
.Ldmac_next_channel:
    mov.l   @r2+, r1
    mov.l   @r1, r0
    and     r6, r0
    mov.l   r0, @r1
    dt      r3
    bf      .Ldmac_next_channel
stage_mask_intc:
    mov.l   .Limr, r1
    mov     #MASK_ALL_SOURCES, r0
    mov     #INTC_IMR_COUNT, r3
.Lintc_next_imr:
    mov.b   r0, @r1
    add     #INTC_IMR_STRIDE, r1
    dt      r3
    bf      .Lintc_next_imr
    mov.l   .Lintmsk, r1
    mov.b   r0, @r1
stage_stop_timers:
    mov.l   .Ltmr, r1
    mov     #TIMER_CHANNELS, r3
    mov     #0, r0
.Ltimer_next_channel:
    mov.b   r0, @(TIMER_INT_OFFSET, r1)
    mov.b   r0, @(TIMER_CTRL_OFFSET, r1)
    add     #TIMER_STRIDE, r1
    dt      r3
    bf      .Ltimer_next_channel
stage_disable_mmu:
    mov.l   .Lmmucr, r1
    mov.l   @r1, r0
    mov     #~MMUCR_AT, r2
    and     r2, r0
    mov     #MMUCR_TI, r2
    or      r2, r0
    mov.l   r0, @r1
    .rept MMUCR_SYNC_NOPS
    nop
    .endr
    mov.l   .Lp2base, r2     /* icbi は P2 のアドレスに対して実行する。SH-4A で MMUCR を変えたあとの命令取得の同期の作法 */
    icbi    @r2
stage_discard_caches:
    /* ocbi は書戻しなしの無効化。ローダが ocbp で書戻し済みの上で P2 から書いたので、残っているのは古い写しだけで、捨ててよい */
    mov.l   .Lloader_area, r1
    mov.l   .Lloader_area_lines, r3
.Ldiscard_loader_area_line:
    ocbi    @r1
    icbi    @r1
    dt      r3
    bf/s    .Ldiscard_loader_area_line
    add     #CACHE_LINE_BYTES, r1
    mov.l   .Lvram_p1, r1
    mov.l   .Lvram_lines, r3
.Ldiscard_vram_line:
    ocbi    @r1
    dt      r3
    bf/s    .Ldiscard_vram_line
    add     #CACHE_LINE_BYTES, r1
    synco
stage_enter_payload:
    mov.l   .Lsp, r15
    mov     #0, r0
    lds     r0, pr
    ldc     r0, gbr
    jmp     @r5
    nop
    .align 2
.Lsr_blocked:         .long SR_MD | SR_BL | SR_IMASK_ALL
.Lvbr:                .long DUMMY_VECTORS_P1
.Ldmaor:              .long 0xFE008060
.Ldmatab:             .long 0xFE00802C, 0xFE00803C, 0xFE00804C, 0xFE00805C, 0xFE00807C, 0xFE00808C
.Limr:                .long 0xA4080080
.Lintmsk:             .long 0xA4140044
.Ltmr:                .long 0xA44D0030
.Lmmucr:              .long SH4A_MMUCR_ADDR
.Lp2base:             .long P2_ADDR(0)
.Lloader_area:        .long LOADER_AREA_P1
.Lloader_area_lines:  .long LOADER_AREA_BYTES / CACHE_LINE_BYTES
.Lvram_p1:            .long VRAM_P1
.Lvram_lines:         .long VRAM_BYTES / CACHE_LINE_BYTES
.Lsp:                 .long STACK_TOP_P1
