/* SPDX-License-Identifier: MIT */
/* ローダの SH-4A 専用の小関数。SR.MD = 1(特権)で動くことが前提(docs/spec/soc-identification.md)。 */
#include <dp10/addrs.h>

    .text
    .align 2
    .global _arch_get_sr
_arch_get_sr:
    rts
    stc     sr, r0

    .global _arch_get_vbr
_arch_get_vbr:
    rts
    stc     vbr, r0

    .global _arch_get_gbr
_arch_get_gbr:
    rts
    stc     gbr, r0

/* IMASK だけを上げる。BL は触らない(TLB ミスなどの例外を OS のハンドラで受けられる状態を保つ) */
    .global _arch_mask_irq
_arch_mask_irq:
    stc     sr, r0
    or      #SR_IMASK_ALL, r0
    ldc     r0, sr
    rts
    nop

    .global _cache_writeback_invalidate_lines
_cache_writeback_invalidate_lines:
.Locbp_next_line:
    ocbp    @r4
    dt      r5
    bf/s    .Locbp_next_line
    add     #CACHE_LINE_BYTES, r4
    synco
    rts
    nop

/* OS のディスパッチャへ jmp する(call でなく)ので、OS の関数は呼び出し元へ直接戻る */
    .global _os_refresh_rect
_os_refresh_rect:
    mov     #OS_SERVICE_REFRESH_RECT, r0
    mov.l   .Ldispatcher_ptr, r1
    mov.l   @r1, r1
    jmp     @r1
    nop
    .align 2
.Ldispatcher_ptr:  .long OS_DISPATCHER_PTR_ADDR
