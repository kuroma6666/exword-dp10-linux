/* SPDX-License-Identifier: MIT */
/* stub のフラットバイナリ(build/stub.bin)を add-in に埋め込む */
    .section .rodata
    .align 2
    .global _stub_blob_start, _stub_blob_end
_stub_blob_start:
    .incbin STUB_BIN
_stub_blob_end:
    .align 2
