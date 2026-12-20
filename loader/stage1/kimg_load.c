/* SPDX-License-Identifier: MIT */
/* カーネルイメージ(kimg)をファイルから R4 へ読む。手順と画面の表示は docs/linux/linux-kernel-load.md 3〜9 節 */
#include "kimg_load.h"
#include "arch.h"
#include "boot_console.h"
#include "ldr_reason.h"
#include "mmio.h"
#include "os_service.h"
#include "ram_check.h"

#define OS_FILE_MODE_READ 1
#define READ_CHUNK_BYTES 0x10000u

struct kimg_path {
    const char *path;
    const char *name;
};
/* 開くのは SD のルートの 8.3 名だけにする。内蔵側と追加コンテンツの置き場の形は、実機で開けなかったので探さない(docs/linux/linux-kernel-load.md 2 節) */
static const struct kimg_path kimg_path_candidates[] = {
    {"\\\\crd0\\dp10kern.bin", "A crd0 root"},
};
#define KIMG_LOAD_TITLE "DP10 LOADER v1 (8.3 kernel name)"
#define KIMG_CANDIDATE_COUNT ((int)(sizeof(kimg_path_candidates) / sizeof(kimg_path_candidates[0])))

#ifdef LOADER_GATE
/* R1 の中の未使用の 256 バイト(R4 の外で、OS に参照されない)。N=60 の書込み先は、今までと同じ P2 の物理 RAM にする(窓の仮想アドレスを
   OS に渡すと、RAM でない番地へ書くおそれがある)。読む前に保存し、読んだ後に戻す */
#define HEADER_SCRATCH_P2 (LOADER_AREA_P2 + 0x0007F800u)
static u32 staged_hdr[KIMG_HEADER_BYTES / 4], scratch_saved[KIMG_HEADER_BYTES / 4];
static int read_header_to_scratch(int fd) {
    int i, tot = 0;
    for (i = 0; i < KIMG_HEADER_BYTES / 4; i++) scratch_saved[i] = MMIO_WORD(HEADER_SCRATCH_P2 + 4u * (u32)i);
    while (tot < KIMG_HEADER_BYTES) {
        int want = KIMG_HEADER_BYTES - tot;
        int got = os_service_call(fd, (int)(HEADER_SCRATCH_P2 + (u32)tot), want, OS_SERVICE_FILE_READ);
        /* 要求より多く返した(と報告した)場合は、書込み先が一時置きの外へ進んだおそれがあるので失敗にする */
        if (got <= 0 || got > want) {
            tot = got < 0 ? got : -1;
            break;
        }
        tot += got;
    }
    for (i = 0; i < KIMG_HEADER_BYTES / 4; i++) {
        if (tot >= 0) staged_hdr[i] = MMIO_WORD(HEADER_SCRATCH_P2 + 4u * (u32)i);
        MMIO_WORD(HEADER_SCRATCH_P2 + 4u * (u32)i) = scratch_saved[i];
    }
    return tot >= 0 ? 0 : tot;
}
/* コミット点の後の失敗。呼び出し側が理由の行を con_buf に作ってから呼ぶ。OS へは戻らない */
__attribute__((noreturn)) static void halt_after_r4_write(void) {
    char t[sizeof(con_buf)];
    int n = con_len, i;
    for (i = 0; i < n; i++) t[i] = con_buf[i];
    con_len = 0;
    con_line = 0;
    con_fill_rect(0, 0, SCREEN_W, SCREEN_H, 0);
    con_puts("STOPPED AFTER R4 WRITE. NO OS RETURN");
    con_flush_line(CON_COL_NG);
    for (i = 0; i < n; i++) con_buf[i] = t[i];
    con_len = n;
    con_flush_line(CON_COL_NG);
    con_puts("RESET REQUIRED");
    con_flush_line(CON_COL_INFO);
    con_puts("IRQ MASKED. HALT");
    con_flush_line(CON_COL_TEXT);
    arch_mask_irq();
    for (;;) __asm__ volatile("nop");
}
#endif

int kimg_load(void) {
    int fd = -1, k, r, size, total, w;
    u32 sum = 0, magic0, magic1, ksize, kdst, kentry;

    con_line = 0;
    con_len = 0;
    con_fill_rect(0, 0, SCREEN_W, SCREEN_H, 0);
    con_puts(KIMG_LOAD_TITLE);
    con_flush_line(CON_COL_TEXT);

#ifdef LOADER_GATE
    con_puts("RAM CHECK R4 0E500000-0FF7FFFF");
#else
    con_puts("RAM TEST R4 0E500000-0FF7FFFF");
#endif
    con_flush_line(CON_COL_INFO);
#ifdef LOADER_GATE
    r = ram_check_restoring();
#else
    r = ram_test_full_pattern();
#endif
    if (r) {
        con_puts("RAM NG code ");
        con_put_dec(r);
        con_puts(" at ");
        con_put_hex32(ram_bad_addr);
        con_flush_line(CON_COL_NG);
        con_puts("BACK TO OS");
        con_flush_line(CON_COL_TEXT);
        con_hold_long();
        return LDR_RAM_BAD;
    }
#ifdef LOADER_GATE
    con_puts("RAM OK (alias none, ");
    con_put_dec(RAM_CHECK_POINTS);
    con_puts(" pts, restored)");
#else
    con_puts("RAM OK (alias none, 26.5MiB)");
#endif
    con_flush_line(CON_COL_OK);

    for (k = 0; k < KIMG_CANDIDATE_COUNT; k++) {
        fd = os_service_call((int)kimg_path_candidates[k].path, OS_FILE_MODE_READ, 0, OS_SERVICE_FILE_OPEN);
        if (con_len) con_puts("  ");
        con_puts(kimg_path_candidates[k].name);
        con_puts("=");
        con_put_dec(fd);
        if (fd >= 0 || (k & 1) || k == KIMG_CANDIDATE_COUNT - 1) con_flush_line(fd >= 0 ? CON_COL_OK : CON_COL_TEXT);
        if (fd >= 0) break;
    }
    if (fd < 0) {
        con_puts("OPEN NG: no path opened");
        con_flush_line(CON_COL_NG);
        con_puts("BACK TO OS");
        con_flush_line(CON_COL_TEXT);
        con_hold_long();
        return LDR_OPEN_FAILED;
    }

    size = os_service_call(fd, 0, 0, OS_SERVICE_FILE_SIZE);
    con_puts("SIZE ");
    con_put_dec(size);
    con_flush_line(size > KIMG_HEADER_BYTES && (u32)size <= KIMG_STAGING_END_PHYS - KIMG_STAGING_PHYS ? CON_COL_OK : CON_COL_NG);
    if (size <= KIMG_HEADER_BYTES || (u32)size > KIMG_STAGING_END_PHYS - KIMG_STAGING_PHYS) {
        os_service_call(fd, 0, 0, OS_SERVICE_FILE_CLOSE);
        con_puts("SIZE NG. BACK TO OS");
        con_flush_line(CON_COL_NG);
        con_hold_long();
        return LDR_SIZE_BAD;
    }
#ifdef LOADER_GATE
    /* コミット点の前。先頭 256 バイトだけを R1 の中へ読んで検査し、開き直す。N=60 が逐次読みか、シークが使えるかは未確認なので、読んだ後は閉じて開き直す。
       ここまでの失敗は R4 に何も書いていないので、今までどおり OS へ戻る */
    r = read_header_to_scratch(fd);
    os_service_call(fd, 0, 0, OS_SERVICE_FILE_CLOSE);
    if (r) {
        con_puts("HDR READ NG ret ");
        con_put_dec(r);
        con_flush_line(CON_COL_NG);
        con_puts("BACK TO OS (R4 UNTOUCHED)");
        con_flush_line(CON_COL_TEXT);
        con_hold_long();
        return LDR_READ_FAILED;
    }
    magic0 = staged_hdr[0];
    magic1 = staged_hdr[1];
    ksize = staged_hdr[3];
    kdst = staged_hdr[4];
    kentry = staged_hdr[5];
    if (!kimg_header_ok(magic0, magic1, staged_hdr[2], ksize, kdst, kentry, staged_hdr[KIMG_ZERO_PAGE_OFFSET / 4], (u32)size)) {
        con_puts("HDR NG magic ");
        con_put_hex32(magic0);
        con_flush_line(CON_COL_NG);
        con_puts("size ");
        con_put_hex32(ksize);
        con_puts(" dst ");
        con_put_hex32(kdst);
        con_flush_line(CON_COL_NG);
        con_puts("BACK TO OS (R4 UNTOUCHED)");
        con_flush_line(CON_COL_TEXT);
        con_hold_long();
        return LDR_HEADER_BAD;
    }
    con_puts("HDR OK size ");
    con_put_hex32(ksize);
    con_puts(" dst ");
    con_put_hex32(kdst);
    con_flush_line(CON_COL_OK);
    fd = os_service_call((int)kimg_path_candidates[k].path, OS_FILE_MODE_READ, 0, OS_SERVICE_FILE_OPEN);
    if (fd < 0 || os_service_call(fd, 0, 0, OS_SERVICE_FILE_SIZE) != size) {
        con_puts("REOPEN NG ret ");
        con_put_dec(fd);
        con_flush_line(CON_COL_NG);
        if (fd >= 0) os_service_call(fd, 0, 0, OS_SERVICE_FILE_CLOSE);
        con_puts("BACK TO OS (R4 UNTOUCHED)");
        con_flush_line(CON_COL_TEXT);
        con_hold_long();
        return LDR_OPEN_FAILED;
    }
    con_puts("COMMIT: R4 WRITE NEXT. NO OS RETURN");
    con_flush_line(CON_COL_INFO);
#endif
    total = 0;
    while (total < size) {
        int want = size - total, got;
        if (want > (int)READ_CHUNK_BYTES) want = (int)READ_CHUNK_BYTES;
        got = os_service_call(fd, (int)(KIMG_STAGING_P2 + (u32)total), want, OS_SERVICE_FILE_READ);
        /* 要求より多く返した(と報告した)場合は、書込み先が R4 の想定範囲の外へ進んだおそれがあるので失敗にする */
        if (got <= 0 || got > want) {
            con_puts("READ NG ret ");
            con_put_dec(got);
            con_puts(" at ");
            con_put_dec(total);
#ifdef LOADER_GATE
            os_service_call(fd, 0, 0, OS_SERVICE_FILE_CLOSE);
            halt_after_r4_write();
#else
            con_flush_line(CON_COL_NG);
            os_service_call(fd, 0, 0, OS_SERVICE_FILE_CLOSE);
            con_puts("BACK TO OS");
            con_flush_line(CON_COL_TEXT);
            con_hold_long();
            return LDR_READ_FAILED;
#endif
        }
        total += got;
        if ((total & 0x7FFFF) < got || total == size) {
            con_puts("READ ");
            con_put_dec(total / 1024);
            con_puts("/");
            con_put_dec(size / 1024);
            con_puts(" KiB");
            con_flush_line(CON_COL_TEXT);
        }
    }
    r = os_service_call(fd, 0, 0, OS_SERVICE_FILE_CLOSE);
    con_puts("CLOSE -> ");
    con_put_dec(r);
    con_flush_line(CON_COL_TEXT);

    for (w = 0; w + 3 < size; w += 4) sum += mmio_read32(KIMG_STAGING_P2 + (u32)w);
    con_puts("BYTES ");
    con_put_dec(total);
    con_puts(" SUM ");
    con_put_hex32(sum);
    con_flush_line(CON_COL_INFO);

#ifdef LOADER_GATE
    /* ヘッダの +0x1C(0 = 和なし)に本体の 32 bit 語の和があれば、一致すること */
    {
        u32 hsum = 0, bsum, want = staged_hdr[7];
        int hw;
        for (hw = 0; hw < KIMG_HEADER_BYTES / 4; hw++) {
            hsum += staged_hdr[hw];
            if (mmio_read32(KIMG_STAGING_P2 + 4u * (u32)hw) != staged_hdr[hw]) {
                con_puts("HDR CHANGED at +");
                con_put_hex32(4u * (u32)hw);
                halt_after_r4_write();
            }
        }
        bsum = sum - hsum;
        con_puts("BODY SUM ");
        con_put_hex32(bsum);
        if (want == 0u) {
            con_puts(" (HDR 1C NONE)");
            con_flush_line(CON_COL_INFO);
        } else if (want != bsum) {
            con_puts(" NG, HDR ");
            con_put_hex32(want);
            halt_after_r4_write();
        } else {
            con_puts(" OK");
            con_flush_line(CON_COL_OK);
        }
    }
    con_puts("ALL OK. JUMP TO KERNEL");
    con_flush_line(CON_COL_OK);
    con_hold();
    return 0;
#else
    magic0 = mmio_read32(KIMG_STAGING_P2);
    magic1 = mmio_read32(KIMG_STAGING_P2 + 4);
    ksize = mmio_read32(KIMG_STAGING_P2 + 0x0C);
    kdst = mmio_read32(KIMG_STAGING_P2 + 0x10);
    kentry = mmio_read32(KIMG_STAGING_P2 + 0x14);
    if (!kimg_header_ok(magic0, magic1, mmio_read32(KIMG_STAGING_P2 + 8), ksize, kdst, kentry, mmio_read32(KIMG_STAGING_P2 + KIMG_ZERO_PAGE_OFFSET), (u32)size)) {
        con_puts("HDR NG magic ");
        con_put_hex32(magic0);
        con_flush_line(CON_COL_NG);
        con_puts("size ");
        con_put_hex32(ksize);
        con_puts(" dst ");
        con_put_hex32(kdst);
        con_flush_line(CON_COL_NG);
        con_puts("BACK TO OS");
        con_flush_line(CON_COL_TEXT);
        con_hold_long();
        return LDR_HEADER_BAD;
    }
    con_puts("HDR OK size ");
    con_put_hex32(ksize);
    con_puts(" dst ");
    con_put_hex32(kdst);
    con_flush_line(CON_COL_OK);
    con_puts("ENTRY ");
    con_put_hex32(kentry);
    con_flush_line(CON_COL_OK);
    con_puts("ALL OK. JUMP TO KERNEL");
    con_flush_line(CON_COL_OK);
    con_hold();
    return 0;
#endif
}
