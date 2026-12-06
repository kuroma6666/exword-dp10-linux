/* SPDX-License-Identifier: MIT */
/* ORIGIN は include/dp10/addrs.h の STAGE_P2 と同じ値 */
ENTRY(_stage)
MEMORY { rom (rx) : org = 0xAD87E000, len = 0x1000 }
SECTIONS { .text : { *(.text) *(.text*) . = ALIGN(4); } > rom /DISCARD/ : { *(.comment) *(.eh_frame) } }
