/* SPDX-License-Identifier: MIT */
#ifndef KIMG_LOAD_H
#define KIMG_LOAD_H

#include <dp10/boot.h>

/* 成功したら 0。失敗したら負の理由コード(ldr_reason.h)で、画面に出してから返す。
   LOADER_GATE では、R4 へ最初に書いたあとの失敗は戻らずに止まる */
int kimg_load(void);

/* kimg ヘッダの検査。副作用は無い(MMIO を読まず、値を引数で受け取る)。
   範囲は引き算で比べ、32 bit の折り返しで通らないようにする。
   entry の物理番地が [kdst, kdst + ksize) に入ることも確かめる。 */
static inline int kimg_header_ok(u32 magic0, u32 magic1, u32 version, u32 ksize, u32 kdst, u32 kentry, u32 file_size) {
    u32 entry_phys = kentry & PHYS_ADDR_MASK;
    return magic0 == KIMG_MAGIC0 && magic1 == KIMG_MAGIC1 && version == KIMG_VERSION &&
           ksize == file_size - (u32)KIMG_HEADER_BYTES && file_size > (u32)KIMG_HEADER_BYTES &&
           kdst >= RAM_PHYS && kdst <= VRAM_PHYS && ksize <= VRAM_PHYS - kdst &&
           (kentry & 0xE0000000u) == 0x80000000u && entry_phys >= kdst && entry_phys - kdst < ksize;
}

#endif
