/* SPDX-License-Identifier: MIT */
/* 入口の状態は docs/linux/linux-boot-protocol.md 3 節 */
    .section .text.start,"ax"
    .global _start
_start:
    mov.l   .Lsbss, r1
    mov.l   .Lebss, r2
    mov     #0, r0
.Lclear_bss:  cmp/hs  r2, r1
    bt      .Lcall_main
    mov.l   r0, @r1
    bra     .Lclear_bss
    add     #4, r1
.Lcall_main:  mov.l   .Lmain, r1
    jsr     @r1
    nop
.Lhalt:  bra     .Lhalt
    nop
    .align 2
.Lsbss: .long _sbss
.Lebss: .long _ebss
.Lmain: .long _main

