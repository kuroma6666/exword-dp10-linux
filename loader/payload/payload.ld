/* SPDX-License-Identifier: MIT */
/* ORIGIN は include/dp10/addrs.h の PAYLOAD_P1、LENGTH は PAYLOAD_MAX_BYTES と同じ値 */
ENTRY(_start)
MEMORY { ram (rwx) : org = 0x8D800000, len = 0x70000 }
SECTIONS
{
  .text : { *(.text.start) *(.text) *(.text*) *(.rodata) *(.rodata*) . = ALIGN(4); } > ram
  .data : { *(.data) *(.data*) . = ALIGN(4); } > ram
  .bss (NOLOAD) : { _sbss = .; *(.bss) *(.bss*) *(COMMON) . = ALIGN(4); _ebss = .; } > ram
  /DISCARD/ : { *(.comment) *(.eh_frame) *(.note*) }
}
