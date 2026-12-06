/* SPDX-License-Identifier: MIT */
/* アドイン(.d01)のリンカスクリプト。値は OS の約束(docs/spec/addin-environment.md 3 節)。
   TEXT は窓 0x70000000 の先頭 0x80 バイトを .d01 のヘッダに空けて置く。DATA は窓 0x74000000 の先頭 0x4C バイト
   (先頭の語がディスパッチャへのポインタ)を空けて置く。 */
ENTRY(_start)

MEMORY
{
    text_area (rx) : ORIGIN = 0x70000080, LENGTH = 0x1FF80
    data_area (w)  : ORIGIN = 0x7400004C, LENGTH = 0x7FB4
}

SECTIONS
{
    .text :
    {
        *(.text.start)
        *(.text)
        *(.text*)
        *(.rodata)
        *(.rodata*)
        . = ALIGN(4);
    } > text_area

    .bss :
    {
        _bss_start = .;
        *(.bss)
        *(.bss*)
        *(COMMON)
        . = ALIGN(4);
        _bss_end = .;
    } > data_area

    /* 初期値は TEXT の末尾に置き、_start が RAM へ写す。4 バイト単位で写すので、両端を 4 バイトに揃える */
    .data :
    {
        _data_start = .;
        *(.data)
        *(.data*)
        . = ALIGN(4);
        _data_end = .;
    } > data_area AT> text_area
    _data_load = LOADADDR(.data);

    /DISCARD/ : { *(.comment) *(.eh_frame) }
}
