/* SPDX-License-Identifier: MIT */
#include "ram_check.h"
#include "arch.h"
#include "mmio.h"

static int ram_alias_detected(u32 a) {
    static const u32 ds[3] = {0x01000000u, 0x02000000u, 0x03000000u};
    int k;
    u32 save;
#ifdef LOADER_GATE
    cache_writeback_invalidate_lines(P1_ADDR(a & PHYS_ADDR_MASK), 1); /* OS のダーティ行を先に書き戻す(保存する値を最新にする) */
#endif
    save = MMIO_WORD(a);
    for (k = 0; k < 3; k++) {
        u32 b = a - ds[k], bsave;
        if (b < P2_ADDR(RAM_PHYS)) continue;
        bsave = MMIO_WORD(b);
        MMIO_WORD(a) = bsave ^ 0xA5C3965Au;
        if (MMIO_WORD(b) != bsave) {
            MMIO_WORD(b) = bsave;
            MMIO_WORD(a) = save;
            return 1;
        }
    }
    MMIO_WORD(a) = save;
    return 0;
}
u32 ram_bad_addr;
#ifdef LOADER_GATE
/* R4 に検査の値を残さないため、各点を書く前に保存して復元する。点の数と位置の理由は docs/linux/linux-kernel-load.md 9.2。
   全域には書かない。OS が使う可能性のあるページへ検査の値を大量に書く害のほうが大きい。 */
static u32 ram_check_addr[RAM_CHECK_POINTS], ram_check_saved[RAM_CHECK_POINTS];
int ram_check_restoring(void) {
    static const u32 pts[3] = {KIMG_STAGING_P2, 0xAF200000u, 0xAFF7FFFCu};
    u32 hi = P2_ADDR(KIMG_STAGING_END_PHYS);
    int k, i, j, n = 0;
    for (k = 0; k < 3; k++) {
        if (ram_alias_detected(pts[k])) {
            ram_bad_addr = pts[k] & 0x1FFFFFFFu;
            return 1;
        }
    }
    ram_check_addr[n++] = KIMG_STAGING_P2;
    for (k = 2; k <= 24; k++) ram_check_addr[n++] = KIMG_STAGING_P2 + (1u << k);
    ram_check_addr[n++] = hi - 4u;
    for (i = 0; i < RAM_CHECK_POINTS; i++) cache_writeback_invalidate_lines(P1_ADDR(ram_check_addr[i] & PHYS_ADDR_MASK), 1);
    for (i = 0; i < RAM_CHECK_POINTS; i++) ram_check_saved[i] = MMIO_WORD(ram_check_addr[i]);
    for (i = 0; i < RAM_CHECK_POINTS; i++) {
        u32 a = ram_check_addr[i];
        int pass;
        for (pass = 0; pass < 2; pass++) {
            u32 v = (a * 0x9E3779B1u) ^ 0x5A5A5A5Au;
            int bad = 0;
            if (pass) v = ~v;
            MMIO_WORD(a) = v;
            if (MMIO_WORD(a) != v) bad = 1;
            for (j = 0; j < RAM_CHECK_POINTS; j++) {
                if (j != i && MMIO_WORD(ram_check_addr[j]) != ram_check_saved[j]) bad = 1;
            }
            if (bad) {
                MMIO_WORD(a) = ram_check_saved[i];
                ram_bad_addr = a & 0x1FFFFFFFu;
                return 2 + pass;
            }
        }
        MMIO_WORD(a) = ram_check_saved[i];
    }
    return 0;
}
#else
int ram_test_full_pattern(void) {
    static const u32 pts[3] = {KIMG_STAGING_P2, 0xAF200000u, 0xAFF7FFFCu};
    u32 a, pat;
    int k;
    for (k = 0; k < 3; k++) {
        if (ram_alias_detected(pts[k])) {
            ram_bad_addr = pts[k] & 0x1FFFFFFFu;
            return 1;
        }
    }
    for (pat = 0; pat < 2; pat++) {
        u32 x = pat ? 0xFFFFFFFFu : 0u;
        for (a = KIMG_STAGING_P2; a < (P2_ADDR(KIMG_STAGING_END_PHYS)); a += 64u) MMIO_WORD(a) = (a ^ x) + pat;
        for (a = KIMG_STAGING_P2; a < (P2_ADDR(KIMG_STAGING_END_PHYS)); a += 64u) {
            if (MMIO_WORD(a) != ((a ^ x) + pat)) {
                ram_bad_addr = a & 0x1FFFFFFFu;
                return 2;
            }
        }
    }
    {
        u32 e = (P2_ADDR(KIMG_STAGING_END_PHYS)) - 4u;
        MMIO_WORD(e) = 0x13579BDFu;
        if (MMIO_WORD(e) != 0x13579BDFu) {
            ram_bad_addr = e & 0x1FFFFFFFu;
            return 3;
        }
        MMIO_WORD(e) = 0u;
    }
    return 0;
}
#endif
