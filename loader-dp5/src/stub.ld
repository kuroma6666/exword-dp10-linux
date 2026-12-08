/* SPDX-License-Identifier: MIT */
/* stub のリンカスクリプト。位置独立なので番地は意味を持たない(0 から並べ、フラットバイナリにする) */
ENTRY(_stub_start)
SECTIONS { .text 0 : { *(.text) *(.text*) } /DISCARD/ : { *(.comment) *(.eh_frame) } }
