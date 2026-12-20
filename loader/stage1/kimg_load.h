/* SPDX-License-Identifier: MIT */
#ifndef KIMG_LOAD_H
#define KIMG_LOAD_H

#include <dp10/boot.h>

/* 成功したら 0。失敗したら負の理由コード(ldr_reason.h)で、画面に出してから返す。
   LOADER_GATE では、R4 へ最初に書いたあとの失敗は戻らずに止まる */
int kimg_load(void);

/* kimg ヘッダの検査。副作用は無い(MMIO を読まず、値を引数で受け取る)。
   範囲は引き算で比べ、32 bit の折り返しで通らないようにする。
   entry の物理番地が [kdst, kdst + ksize) に入ることも確かめる。
   本体は 4 の倍数の大きさで、最終位置も 4 の倍数(tools/mkkimg.py が 0 で埋める)。
   本体は、ローダがキャッシュを追い出す範囲(KERNEL_FLUSH_AREA)の中に収まること。
   zero_page は 0(作らない)か、本体の中の 4 KiB 境界の 4 KiB で、entry を含まない
   (kboot がその 4 KiB を 0 で埋めるため)。 */
static inline int kimg_header_ok(u32 magic0, u32 magic1, u32 version, u32 ksize, u32 kdst, u32 kentry, u32 zero_page, u32 file_size) {
    u32 entry_phys = kentry & PHYS_ADDR_MASK;
    if (magic0 != KIMG_MAGIC0 || magic1 != KIMG_MAGIC1 || version != KIMG_VERSION) return 0;
    if (file_size <= (u32)KIMG_HEADER_BYTES || ksize != file_size - (u32)KIMG_HEADER_BYTES) return 0;
    if ((kdst & 3u) != 0) return 0;
    if ((ksize & 3u) != 0) return 0;
    if ((kentry & 1u) != 0) return 0;
    if (kdst < RAM_PHYS || kdst > VRAM_PHYS || ksize > VRAM_PHYS - kdst) return 0;
    if (kdst > KERNEL_FLUSH_AREA_END_PHYS || ksize > KERNEL_FLUSH_AREA_END_PHYS - kdst) return 0;
    if ((kentry & 0xE0000000u) != 0x80000000u || entry_phys < kdst || entry_phys - kdst >= ksize) return 0;
    if (zero_page != 0) {
        if ((zero_page & (KIMG_ZERO_PAGE_BYTES - 1u)) != 0) return 0;
        if (ksize < KIMG_ZERO_PAGE_BYTES || zero_page < kdst || zero_page - kdst > ksize - KIMG_ZERO_PAGE_BYTES) return 0;
        if (entry_phys >= zero_page && entry_phys - zero_page < KIMG_ZERO_PAGE_BYTES) return 0;
    }
    return 1;
}

#endif
