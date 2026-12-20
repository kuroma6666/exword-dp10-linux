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

    expect("normal", kimg_header_ok(m0, m1, ver, ksize, dst, entry, file_size), 1);
    /* 折り返し: kdst + ksize が 32 bit で巻き戻る。変更前の式は通し、新しい検査は落とす */
    expect("wrap old passes", old_ok(m0, m1, ver, 0x200000u, 0xFFFFF000u, 0x8C000000u, 0x200000u + KIMG_HEADER_BYTES), 1);
    expect("wrap new rejects", kimg_header_ok(m0, m1, ver, 0x200000u, 0xFFFFF000u, 0x8C000000u, 0x200000u + KIMG_HEADER_BYTES), 0);
    /* 折り返し2: kdst は RAM 先頭、entry は範囲内。範囲の式を加算に戻すと
       kdst + ksize が巻き戻って通ってしまうので、引き算の検査だけが落とす */
    expect("wrap2 old passes", old_ok(m0, m1, ver, 0xF4000000u, RAM_PHYS, 0x8C000000u, 0xF4000100u), 1);
    expect("wrap2 new rejects", kimg_header_ok(m0, m1, ver, 0xF4000000u, RAM_PHYS, 0x8C000000u, 0xF4000100u), 0);
    /* 境界ちょうど: kdst + ksize == VRAM_PHYS */
    expect("boundary exact", kimg_header_ok(m0, m1, ver, VRAM_PHYS - dst, dst, entry, VRAM_PHYS - dst + KIMG_HEADER_BYTES), 1);
    expect("boundary +1", kimg_header_ok(m0, m1, ver, VRAM_PHYS - dst + 1u, dst, entry, VRAM_PHYS - dst + 1u + KIMG_HEADER_BYTES), 0);
    expect("dst below RAM", kimg_header_ok(m0, m1, ver, ksize, RAM_PHYS - 4u, entry, file_size), 0);
    /* entry が範囲の前と後 */
    expect("entry before old passes", old_ok(m0, m1, ver, ksize, dst, 0x80000000u | (dst - 4u), file_size), 1);
    expect("entry before", kimg_header_ok(m0, m1, ver, ksize, dst, 0x80000000u | (dst - 4u), file_size), 0);
    expect("entry at start", kimg_header_ok(m0, m1, ver, ksize, dst, 0x80000000u | dst, file_size), 1);
    expect("entry at end-4", kimg_header_ok(m0, m1, ver, ksize, dst, 0x80000000u | (dst + ksize - 4u), file_size), 1);
    expect("entry at end old passes", old_ok(m0, m1, ver, ksize, dst, 0x80000000u | (dst + ksize), file_size), 1);
    expect("entry at end", kimg_header_ok(m0, m1, ver, ksize, dst, 0x80000000u | (dst + ksize), file_size), 0);
    expect("entry wrong area", kimg_header_ok(m0, m1, ver, ksize, dst, 0xA0000000u | (dst + 0x10000u), file_size), 0);
    /* magic・version・size の不一致 */
    expect("magic0", kimg_header_ok(m0 ^ 1u, m1, ver, ksize, dst, entry, file_size), 0);
    expect("magic1", kimg_header_ok(m0, m1 ^ 1u, ver, ksize, dst, entry, file_size), 0);
    expect("version", kimg_header_ok(m0, m1, ver + 1u, ksize, dst, entry, file_size), 0);
    expect("size mismatch", kimg_header_ok(m0, m1, ver, ksize, dst, entry, file_size + 4u), 0);
    /* 実際に作った dp10.kimg のヘッダ値(2026-12-20 ビルド、2785844 bytes) */
    expect("built dp10.kimg", kimg_header_ok(m0, m1, ver, 2785588u, 0x0C001000u, 0x8C002000u, 2785844u), 1);

    printf(failures ? "%d failures\n" : "all ok\n", failures);
    return failures != 0;
}
