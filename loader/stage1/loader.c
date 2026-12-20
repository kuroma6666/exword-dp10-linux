/* SPDX-License-Identifier: MIT */
/* DP10 ローダ(ADDIN = .d01)のステージ 1。OS 上で動き、割込みを止め、ステージ 2 へ jmp する。
   手順の詳細と根拠は docs/linux/linux-boot-protocol.md 4 節。 */
#include <dp10/boot.h>
#include "arch.h"
#include "mmio.h"
#include "ldr_reason.h"
#include "os_service.h"

extern const u8 stage_start[], stage_end[];
extern const u8 payload_start[], payload_end[];

#define INSN_BRA_SELF_NOP 0xAFFE0009u

static void copy_to_p2(u32 dst_p2, const u8 *src, u32 n) {
    volatile u8 *d = (volatile u8 *)dst_p2;
    u32 i;
    for (i = 0; i < n; i++) d[i] = src[i];
}

#ifdef LOADER_KIMG_LOAD
#include "boot_console.h"
#include "kimg_load.h"
#endif

#ifdef LOADER_KERNEL
/* 追い出す範囲の定数は include/dp10/addrs.h(kimg ヘッダの検査と共有) */
#define KERNEL_FLUSH_AREA_LINES (KERNEL_FLUSH_AREA_BYTES / CACHE_LINE_BYTES)

static u32 staged_kimg_field(u32 offset) { return mmio_read32(KIMG_STAGING_P2 + offset); }

static int kimg_is_staged(void) {
    return staged_kimg_field(KIMG_MAGIC0_OFFSET) == KIMG_MAGIC0 && staged_kimg_field(KIMG_MAGIC1_OFFSET) == KIMG_MAGIC1 &&
           staged_kimg_field(KIMG_VERSION_OFFSET) == KIMG_VERSION;
}
#endif

#ifdef LOADER_GATE
/* OS が「終了」とみなすのは -2 だけ(静的)。-12 を返した版は XD-JTY6030 で固まり、入口が呼び直されたと見られる(実機)。
   そのため dp10ldh は OS へ戻る全経路を -2 にし、理由コードは引数に残す。他の変種は理由コードをそのまま返す */
#define LDR_RETURN_TO_OS(reason) ((void)(reason), -2)
#else
#define LDR_RETURN_TO_OS(reason) (reason)
#endif

#ifdef LOADER_GATE
#ifndef LOADER_KIMG_LOAD
#error "LOADER_GATE needs LOADER_KIMG_LOAD (the one-line display uses kimg_load.c)"
#endif
#include "ldr_gate.h"

/* 表の全行について、版表の値とローダの定数の一致を確かめる。行を足したら、ここにも足す */
#define LDR_CHK_ROW(P)                                                                                                    \
    _Static_assert(LDR_##P##_VRAM_P2 == VRAM_P2, "VRAM " #P);                                                             \
    _Static_assert(LDR_##P##_R4_LO == KIMG_STAGING_PHYS && LDR_##P##_R4_HI == KIMG_STAGING_END_PHYS, "R4 " #P);           \
    _Static_assert(LDR_##P##_R1_LO == LOADER_AREA_PHYS && LDR_##P##_R1_SIZE == LOADER_AREA_BYTES, "R1 " #P)
LDR_CHK_ROW(CY761);
LDR_CHK_ROW(CY762);
_Static_assert(LDR_VER_COUNT == 2u, "LDR_CHK_ROW の行数");
#ifdef LOADER_KERNEL
#define LDR_CHK_KERN(P) \
    _Static_assert(LDR_##P##_KERN_P1 == KERNEL_FLUSH_AREA_P1 && LDR_##P##_KERN_SIZE == KERNEL_FLUSH_AREA_BYTES, "kernel area " #P)
LDR_CHK_KERN(CY761);
LDR_CHK_KERN(CY762);
#endif

/* con_draw_char が VRAM へ書くので、版が不明なときの 1 行表示は、LDSA1R が VRAM の先頭のときに限る */
static int ldr_gate_fail(u32 status, const struct dp10_identity *id, const struct dp10_fw_headers *fw) {
    if (status != DP10_GATE_UNKNOWN_VERSION) return LDR_RETURN_TO_OS(LDR_NOT_DP10);
    if (mmio_read32(DP10_LCDC_LDSA1R_ADDR) != VRAM_PHYS) return LDR_RETURN_TO_OS(LDR_UNKNOWN_FW);
    con_line = 0;
    con_len = 0;
    con_puts("DPLK NG FW D=");
    con_put_hex32(id->dispatcher);
    con_puts(" T=");
    con_put_hex32(id->service_table);
    con_puts(" B=");
    con_put_hex32(fw->b.sum);
    con_flush_line(CON_COL_NG);
    con_hold_long();
    return LDR_RETURN_TO_OS(LDR_UNKNOWN_FW);
}
#endif

/* arg が NULL のときは初期化の呼び出しではないものとして扱う(NULL 参照で落ちない) */
static int is_initial_call(const void *arg) { return arg != 0 && *(const long *)arg == 1; }

static void save_cpu_state_to_bootinfo(volatile struct bootinfo *bi) {
    mmio_write32((u32)&bi->old_sr, arch_get_sr());
    mmio_write32((u32)&bi->old_vbr, arch_get_vbr());
    mmio_write32((u32)&bi->old_gbr, arch_get_gbr());
    mmio_write32((u32)&bi->old_mmucr, mmio_read32(SH4A_MMUCR_ADDR));
    mmio_write32((u32)&bi->old_ccr, mmio_read32(SH4A_CCR_ADDR));
    mmio_write32((u32)&bi->pvr, mmio_read32(SH4A_PVR_ADDR));
    mmio_write32((u32)&bi->prr, mmio_read32(SH4A_PRR_ADDR));
}

/* 先に P1 の古い写し(ダーティ行)を書戻して無効化してから、P2 で書く。順序が逆だと、古いダーティ行が新しい内容を潰す */
static void flush_stale_cache_lines(void) {
    cache_writeback_invalidate_lines(LOADER_AREA_P1, LOADER_AREA_BYTES / CACHE_LINE_BYTES);
#ifdef LOADER_KERNEL
    cache_writeback_invalidate_lines(KERNEL_FLUSH_AREA_P1, KERNEL_FLUSH_AREA_LINES);
#endif
}

static void write_bootinfo(volatile struct bootinfo *bi, u32 flags, u32 payload_bytes) {
    mmio_write32((u32)&bi->magic, BOOT_MAGIC);
#ifdef LOADER_KERNEL
    mmio_write32((u32)&bi->version, BOOT_VERSION_K);
#else
    mmio_write32((u32)&bi->version, BOOT_VERSION);
#endif
    mmio_write32((u32)&bi->size, sizeof(struct bootinfo));
    mmio_write32((u32)&bi->flags, flags);
    mmio_write32((u32)&bi->vram_phys, VRAM_PHYS);
    mmio_write32((u32)&bi->screen_w, SCREEN_W);
    mmio_write32((u32)&bi->screen_h, SCREEN_H);
    mmio_write32((u32)&bi->pixfmt, PIXFMT_RGB565_BE);
    mmio_write32((u32)&bi->ram_base, RAM_PHYS);
    mmio_write32((u32)&bi->ram_size, RAM_BYTES);
    mmio_write32((u32)&bi->payload_phys, LOADER_AREA_PHYS);
    mmio_write32((u32)&bi->payload_size, payload_bytes);
    mmio_write32((u32)&bi->free_lo, LOADER_AREA_PHYS);
    mmio_write32((u32)&bi->free_hi, LOADER_AREA_PHYS + LOADER_AREA_BYTES);
    /* 残りの欄は 0 で初期化する。R1 がゼロ初期化されていることに依存しない
       (失敗して OS へ戻った後の再実行や、別のアドインが R1 を使った後でも古い値を渡さない)。
       cmdline と kernel_*・zero_page は LOADER_KERNEL のとき、reserved[0] は
       LOADER_GATE のときに、この後で上書きされる */
    mmio_write32((u32)&bi->cmdline, 0);
    mmio_write32((u32)&bi->initrd_start, 0);
    mmio_write32((u32)&bi->initrd_size, 0);
    mmio_write32((u32)&bi->kernel_src, 0);
    mmio_write32((u32)&bi->kernel_dst, 0);
    mmio_write32((u32)&bi->kernel_size, 0);
    mmio_write32((u32)&bi->kernel_entry, 0);
    mmio_write32((u32)&bi->zero_page, 0);
    mmio_write32((u32)&bi->reserved[0], 0);
    mmio_write32((u32)&bi->reserved[1], 0);
    mmio_write32((u32)&bi->reserved[2], 0);
}

#ifdef LOADER_KERNEL
static void copy_kimg_description_to_bootinfo(volatile struct bootinfo *bi) {
    u32 k;
    mmio_write32((u32)&bi->kernel_src, KIMG_STAGING_PHYS + KIMG_HEADER_BYTES);
    mmio_write32((u32)&bi->kernel_dst, staged_kimg_field(KIMG_DST_OFFSET));
    mmio_write32((u32)&bi->kernel_size, staged_kimg_field(KIMG_SIZE_OFFSET));
    mmio_write32((u32)&bi->kernel_entry, staged_kimg_field(KIMG_ENTRY_OFFSET));
    mmio_write32((u32)&bi->zero_page, staged_kimg_field(KIMG_ZERO_PAGE_OFFSET));
    for (k = 0; k < KIMG_CMDLINE_BYTES; k += 4) mmio_write32(CMDLINE_P2 + k, staged_kimg_field(KIMG_CMDLINE_OFFSET + k));
    mmio_write32(CMDLINE_P2 + KIMG_CMDLINE_MAX_CHARS, 0);
    mmio_write32((u32)&bi->cmdline, CMDLINE_P1);
}
#endif

static void jump_to_stage2(void) {
    register u32 r4 __asm__("r4") = BOOTINFO_P1;
    register u32 r5 __asm__("r5") = PAYLOAD_P1;
    __asm__ volatile("jmp @%2\n\tnop" : : "r"(r4), "r"(r5), "r"(STAGE_P2) : "memory");
}

static void write_dummy_vectors(void) {
    u32 i;
    for (i = 0; i < DUMMY_VECTORS_BYTES; i += 4) mmio_write32(DUMMY_VECTORS_P2 + i, 0);
    mmio_write32(DUMMY_VECTORS_P2 + VECTOR_GENERAL_EXCEPTION_OFFSET, INSN_BRA_SELF_NOP);
    mmio_write32(DUMMY_VECTORS_P2 + VECTOR_TLB_MISS_OFFSET, INSN_BRA_SELF_NOP);
    mmio_write32(DUMMY_VECTORS_P2 + VECTOR_INTERRUPT_OFFSET, INSN_BRA_SELF_NOP);
}

int main(void *arg) {
    u32 payload_bytes = (u32)(payload_end - payload_start);
    u32 stage_bytes = (u32)(stage_end - stage_start);
    u32 flags = 0;
#ifdef LOADER_GATE
    u32 gate_id = 0;
#endif
    volatile struct bootinfo *bi = (volatile struct bootinfo *)BOOTINFO_P2;

    /* arg = 1 は、読み込み直後の初期化の呼び出し。OS は戻り値を捨て、終了とみなすのは -2 だけなので、-1 で害はない */
    if (is_initial_call(arg)) return LDR_INITIAL_CALL;
    if (payload_bytes > PAYLOAD_MAX_BYTES || stage_bytes > STAGE_MAX_BYTES) return LDR_PAYLOAD_TOO_BIG;
#ifdef LOADER_GATE
    {
        struct dp10_identity id;
        struct dp10_fw_headers fw;
        u32 status;
        const struct ldr_ver *ver = ldr_gate(&status, &id, &fw);
        if (ver == 0) return ldr_gate_fail(status, &id, &fw);
        gate_id = ver->id;
        flags |= BF_GATED;
    }
#endif
#ifdef LOADER_KIMG_LOAD
    {
        int reason = kimg_load();
        if (reason) return LDR_RETURN_TO_OS(reason);
    }
#endif
#ifdef LOADER_KERNEL
    if (!kimg_is_staged()) return LDR_RETURN_TO_OS(LDR_NO_KIMG);
#endif

#ifdef LOADER_REFRESH
    /* 割込みを止める前に呼ぶ。OS の画面更新の完了は割込み(フレーム終了)を使う */
    os_refresh_full_screen();
    flags |= BF_REFRESHED;
#endif
    arch_mask_irq();

    save_cpu_state_to_bootinfo(bi);
    flush_stale_cache_lines();
    copy_to_p2(STAGE_P2, stage_start, stage_bytes);
    copy_to_p2(PAYLOAD_P2, payload_start, payload_bytes);
    write_dummy_vectors();
    write_bootinfo(bi, flags, payload_bytes);
#ifdef LOADER_GATE
    mmio_write32((u32)&bi->reserved[0], gate_id);
#endif
#ifdef LOADER_KERNEL
    copy_kimg_description_to_bootinfo(bi);
#endif

    jump_to_stage2();
    return LDR_UNREACHABLE;
}
