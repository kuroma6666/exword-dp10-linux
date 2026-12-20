/* SPDX-License-Identifier: MIT */
/* kimg_header_ok のホスト試験。make check-kimg-header で実行する */
#include <stdio.h>
#include "kimg_load.h"

static int failures;

/* 変更前の式。折り返しの例を通してしまうことを確かめる */
static int old_ok(u32 magic0, u32 magic1, u32 version, u32 ksize, u32 kdst, u32 kentry, u32 file_size) {
    return !(magic0 != KIMG_MAGIC0 || magic1 != KIMG_MAGIC1 || version != KIMG_VERSION ||
             ksize + KIMG_HEADER_BYTES != file_size || kdst < RAM_PHYS ||
             kdst + ksize > VRAM_PHYS || (kentry & 0xE0000000u) != 0x80000000u);
}

static void expect(const char *name, int got, int want) {
    if (got != want) {
        printf("FAIL %s: got %d want %d\n", name, got, want);
        failures++;
    } else {
        printf("ok %s\n", name);
    }
}

int main(void) {
    const u32 m0 = KIMG_MAGIC0, m1 = KIMG_MAGIC1, ver = KIMG_VERSION;
    const u32 dst = RAM_PHYS + 0x10000u, entry = 0x80000000u | (dst + 0x10000u);
    const u32 ksize = 0x200000u, file_size = ksize + KIMG_HEADER_BYTES;
    const u32 zp = dst; /* 実物の形: ゼロページは本体の先頭の 4 KiB、entry はその後 */

    expect("normal", kimg_header_ok(m0, m1, ver, ksize, dst, entry, zp, file_size), 1);
    expect("zero_page none", kimg_header_ok(m0, m1, ver, ksize, dst, entry, 0, file_size), 1);
    /* 折り返し: kdst + ksize が 32 bit で巻き戻る。変更前の式は通し、新しい検査は落とす */
    expect("wrap old passes", old_ok(m0, m1, ver, 0x200000u, 0xFFFFF000u, 0x8C000000u, 0x200000u + KIMG_HEADER_BYTES), 1);
    expect("wrap new rejects", kimg_header_ok(m0, m1, ver, 0x200000u, 0xFFFFF000u, 0x8C000000u, 0, 0x200000u + KIMG_HEADER_BYTES), 0);
    /* 折り返し2: kdst は RAM 先頭、entry は範囲内。範囲の式を加算に戻すと
       kdst + ksize が巻き戻って通ってしまうので、引き算の検査だけが落とす */
    expect("wrap2 old passes", old_ok(m0, m1, ver, 0xF4000000u, RAM_PHYS, 0x8C000000u, 0xF4000100u), 1);
    expect("wrap2 new rejects", kimg_header_ok(m0, m1, ver, 0xF4000000u, RAM_PHYS, 0x8C000000u, 0, 0xF4000100u), 0);
    /* 境界ちょうど: kdst + ksize == キャッシュを追い出す範囲の終わり */
    expect("flush boundary exact",
           kimg_header_ok(m0, m1, ver, KERNEL_FLUSH_AREA_END_PHYS - dst, dst, entry, zp, KERNEL_FLUSH_AREA_END_PHYS - dst + KIMG_HEADER_BYTES), 1);
    expect("flush boundary +4",
           kimg_header_ok(m0, m1, ver, KERNEL_FLUSH_AREA_END_PHYS - dst + 4u, dst, entry, zp, KERNEL_FLUSH_AREA_END_PHYS - dst + 4u + KIMG_HEADER_BYTES), 0);
    /* 追い出す範囲の終わりから始まる本体(VRAM の手前でも落とす) */
    expect("dst at flush end",
           kimg_header_ok(m0, m1, ver, 0x1000u, KERNEL_FLUSH_AREA_END_PHYS, 0x80000000u | KERNEL_FLUSH_AREA_END_PHYS, 0, 0x1000u + KIMG_HEADER_BYTES), 0);
    /* 追い出す範囲の終わりより後ろから始まる本体。dst の上限を外すと、引き算が折り返して通る */
    expect("dst past flush end",
           kimg_header_ok(m0, m1, ver, 0x1000u, KERNEL_FLUSH_AREA_END_PHYS + 0x100000u, 0x80000000u | (KERNEL_FLUSH_AREA_END_PHYS + 0x100000u), 0, 0x1000u + KIMG_HEADER_BYTES), 0);
    expect("dst below RAM", kimg_header_ok(m0, m1, ver, ksize, RAM_PHYS - 4u, entry, 0, file_size), 0);
    /* entry が範囲の前と後 */
    expect("entry before old passes", old_ok(m0, m1, ver, ksize, dst, 0x80000000u | (dst - 4u), file_size), 1);
    expect("entry before", kimg_header_ok(m0, m1, ver, ksize, dst, 0x80000000u | (dst - 4u), zp, file_size), 0);
    expect("entry at start", kimg_header_ok(m0, m1, ver, ksize, dst, 0x80000000u | dst, 0, file_size), 1);
    expect("entry at end-4", kimg_header_ok(m0, m1, ver, ksize, dst, 0x80000000u | (dst + ksize - 4u), zp, file_size), 1);
    expect("entry at end old passes", old_ok(m0, m1, ver, ksize, dst, 0x80000000u | (dst + ksize), file_size), 1);
    expect("entry at end", kimg_header_ok(m0, m1, ver, ksize, dst, 0x80000000u | (dst + ksize), zp, file_size), 0);
    expect("entry wrong area", kimg_header_ok(m0, m1, ver, ksize, dst, 0xA0000000u | (dst + 0x10000u), zp, file_size), 0);
    /* magic・version・size の不一致 */
    expect("magic0", kimg_header_ok(m0 ^ 1u, m1, ver, ksize, dst, entry, zp, file_size), 0);
    expect("magic1", kimg_header_ok(m0, m1 ^ 1u, ver, ksize, dst, entry, zp, file_size), 0);
    expect("version", kimg_header_ok(m0, m1, ver + 1u, ksize, dst, entry, zp, file_size), 0);
    expect("size mismatch", kimg_header_ok(m0, m1, ver, ksize, dst, entry, zp, file_size + 4u), 0);
    /* 位置と大きさの倍数 */
    expect("dst not multiple of 4", kimg_header_ok(m0, m1, ver, ksize, dst + 2u, entry, 0, file_size), 0);
    expect("ksize not multiple of 4", kimg_header_ok(m0, m1, ver, ksize + 1u, dst, entry, zp, file_size + 1u), 0);
    expect("ksize +2", kimg_header_ok(m0, m1, ver, ksize + 2u, dst, entry, zp, file_size + 2u), 0);
    expect("entry odd", kimg_header_ok(m0, m1, ver, ksize, dst, entry + 1u, zp, file_size), 0);
    /* zero_page: 境界・収まり・entry との重なり */
    expect("zero_page misaligned", kimg_header_ok(m0, m1, ver, ksize, dst, entry, dst + 4u, file_size), 0);
    expect("zero_page before body", kimg_header_ok(m0, m1, ver, ksize, dst, entry, dst - KIMG_ZERO_PAGE_BYTES, file_size), 0);
    expect("zero_page at body end", kimg_header_ok(m0, m1, ver, ksize, dst, entry, dst + ksize, file_size), 0);
    /* 本体の大きさが 4 KiB の倍数でないとき、境界に合っていてもはみ出す */
    expect("zero_page crosses body end",
           kimg_header_ok(m0, m1, ver, 0x200800u, dst, entry, dst + 0x200000u, 0x200800u + KIMG_HEADER_BYTES), 0);
    expect("zero_page last page", kimg_header_ok(m0, m1, ver, ksize, dst, entry, dst + ksize - KIMG_ZERO_PAGE_BYTES, file_size), 1);
    expect("zero_page body smaller than page",
           kimg_header_ok(m0, m1, ver, 0x800u, dst, 0x80000000u | (dst + 0x400u), dst, 0x800u + KIMG_HEADER_BYTES), 0);
    /* 本体が 4 KiB より小さく、zero_page が本体の外。大きさの条件を外すと、引き算が折り返して通る */
    expect("zero_page past small body",
           kimg_header_ok(m0, m1, ver, 0x800u, dst, 0x80000000u | (dst + 0x400u), dst + KIMG_ZERO_PAGE_BYTES, 0x800u + KIMG_HEADER_BYTES), 0);
    expect("entry in zero_page", kimg_header_ok(m0, m1, ver, ksize, dst, entry, dst + 0x10000u, file_size), 0);
    expect("entry at zero_page end-2", kimg_header_ok(m0, m1, ver, ksize, dst, 0x80000000u | (dst + 0x10FFEu), dst + 0x10000u, file_size), 0);
    expect("entry at zero_page end", kimg_header_ok(m0, m1, ver, ksize, dst, 0x80000000u | (dst + 0x11000u), dst + 0x10000u, file_size), 1);
    /* 実際に作った dp10.kimg のヘッダ値(2026-12-20 ビルド、2785844 bytes。zero_page は dst と同じ) */
    expect("built dp10.kimg", kimg_header_ok(m0, m1, ver, 2785588u, 0x0C001000u, 0x8C002000u, 0x0C001000u, 2785844u), 1);

    printf(failures ? "%d failures\n" : "all ok\n", failures);
    return failures != 0;
}
