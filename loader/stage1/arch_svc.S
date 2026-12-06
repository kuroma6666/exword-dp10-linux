/* SPDX-License-Identifier: MIT */
/* OS のサービス番号 n を、引数 (a, b, c) = (r4, r5, r6) で呼ぶ。n(r7)を r0 へ移してディスパッチャへ jmp する */
#include <dp10/addrs.h>

    .text
    .align 2
    .global _os_service_call
_os_service_call:
    mov     r7, r0
    mov.l   .Ldispatcher_ptr, r1
    mov.l   @r1, r1
    jmp     @r1
    nop
    .align 2
.Ldispatcher_ptr:  .long OS_DISPATCHER_PTR_ADDR
