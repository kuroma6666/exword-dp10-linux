/* SPDX-License-Identifier: MIT */
/* dp5ld の SH-4A 専用の小関数(C から呼ぶ)。特権モード(SR.MD=1)で動くことが前提(add-in は MD=1 で起動する。実機で SR を読んで確かめた: SR=0x40000000)。 */
    .text
    .align 2
/* u32 arch_mask_irq(void): SR.IMASK を 15 にして、変更前の SR を返す。BL は触らない(TLB ミスは OS のハンドラで受けられる状態を保つ) */
    .global _arch_mask_irq
_arch_mask_irq:
    stc     sr, r0
    mov     r0, r2
    or      #0xF0, r0
    ldc     r0, sr
    rts
    mov     r2, r0

/* void arch_set_sr(u32 sr): 失敗時に IMASK を元へ戻す(呼ぶのは arch_mask_irq の後だけ) */
    .global _arch_set_sr
_arch_set_sr:
    ldc     r4, sr
    rts
    nop

/* void arch_ocbp_range(u32 addr, u32 nlines): 32 バイトごとに ocbp(書戻して無効化)。addr は P1 のアドレス */
    .global _arch_ocbp_range
_arch_ocbp_range:
1:  ocbp    @r4
    dt      r5
    bf/s    1b
    add     #32, r4
    synco
    rts
    nop

/* int arch_svc(int a, int b, int c, int n): OS サービス N=n を (r4, r5, r6) = (a, b, c) で呼ぶ。r7 の n を r0 へ移して *(0x74000000) のディスパッチャへ jmp
   (PR は呼び出し元のまま。SDK の DEFINE_SYSCALL と同じ形。docs/spec/addin-environment.md 4 節) */
    .global _arch_svc
_arch_svc:
    mov     r7, r0
    mov.l   1f, r1
    mov.l   @r1, r1
    jmp     @r1
    nop
    .align 2
1:  .long 0x74000000

/* void arch_goto(u32 addr): addr(P2 の stub)へ jmp。戻らない */
    .global _arch_goto
_arch_goto:
    jmp     @r4
    nop

/* void arch_synco(void) */
    .global _arch_synco
_arch_synco:
    synco
    rts
    nop
