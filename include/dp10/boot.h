/* SPDX-License-Identifier: MIT */
/* DP10 ブートプロトコル v0(docs/linux/linux-boot-protocol.md)の bootinfo 構造体と定数。
   ローダ(loader/)、ステージ 2(stage.S)、ペイロード(payload/)が共有する。数値はビッグエンディアンの 32 bit 語。 */
#ifndef DP10BOOT_H
#define DP10BOOT_H

#include <dp10/addrs.h>

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;

#define BOOT_MAGIC 0x44503130u /* 'DP10' */
#define BOOT_VERSION 0u
#define BOOT_VERSION_K 1u

#define BF_REFRESHED 0x1u /* ローダが引き継ぎ前に OS の N=1 全画面更新を呼んだ */
#define BF_GATED 0x2u     /* 機種・FW 版の照合(dp10ldh)を通った。reserved[0] に版 ID */

#define KIMG_MAGIC0 0x4450314Bu /* 'DP1K' */
#define KIMG_MAGIC1 0x494D4731u /* 'IMG1' */
#define KIMG_VERSION 1u
#define KIMG_HEADER_BYTES 0x100 /* int にする(ファイルの大きさ int との比較が符号付きのまま) */

#define KIMG_ZERO_PAGE_BYTES 0x1000u /* kboot が 0 で埋めるゼロページの大きさ */

#define KIMG_CMDLINE_BYTES 0xE0
/* ローダは最後の語を 0 にして NUL 終端を保証するので、渡せる文字数はその手前まで(tools/mkkimg.py の CMDLINE_MAX_CHARS と同じ) */
#define KIMG_CMDLINE_MAX_CHARS (KIMG_CMDLINE_BYTES - 4)

#define PIXFMT_RGB565_BE 1u /* ビッグエンディアンの 16 bit 語。1 行 screen_w 画素 */

struct bootinfo {
    u32 magic;
    u32 version;
    u32 size;
    u32 flags; /* BF_* */
    u32 vram_phys;
    u32 screen_w;
    u32 screen_h;
    u32 pixfmt; /* PIXFMT_* */
    u32 ram_base;
    u32 ram_size; /* 64 MiB は仮定(docs/linux/linux-boot-protocol.md 8 節) */
    u32 payload_phys;
    u32 payload_size;
    u32 free_lo; /* ローダが置き場に使った帯(物理)。下端 */
    u32 free_hi; /* 上端(含まない) */
    u32 old_sr;  /* 引き継ぎ前の値(診断用) */
    u32 old_vbr;
    u32 old_gbr;
    u32 old_mmucr;
    u32 old_ccr;
    u32 pvr;
    u32 prr;
    u32 cmdline;      /* NUL 終端のコマンドラインの P1 アドレス。0 = なし */
    u32 initrd_start; /* P1 アドレス。0 = なし */
    u32 initrd_size;
    /* v1(カーネル起動)。v0 のローダは 0 のまま */
    u32 kernel_src;   /* フラットバイナリの段階配置の物理アドレス */
    u32 kernel_dst;   /* 最終位置の物理アドレス。kboot がここへ写す */
    u32 kernel_size;
    u32 kernel_entry; /* P1 アドレス */
    u32 zero_page;    /* Linux/SH のゼロページの物理アドレス。0 = 作らない */
    u32 reserved[3];  /* [0] = 照合した版 ID(BF_GATED のとき有効。それ以外は 0) */
};

#define BOOTINFO_FIELD_AT(field, off) _Static_assert(__builtin_offsetof(struct bootinfo, field) == (off), "bootinfo." #field)
BOOTINFO_FIELD_AT(magic, 0x00);
BOOTINFO_FIELD_AT(version, 0x04);
BOOTINFO_FIELD_AT(size, 0x08);
BOOTINFO_FIELD_AT(flags, 0x0C);
BOOTINFO_FIELD_AT(vram_phys, 0x10);
BOOTINFO_FIELD_AT(screen_w, 0x14);
BOOTINFO_FIELD_AT(screen_h, 0x18);
BOOTINFO_FIELD_AT(pixfmt, 0x1C);
BOOTINFO_FIELD_AT(ram_base, 0x20);
BOOTINFO_FIELD_AT(ram_size, 0x24);
BOOTINFO_FIELD_AT(payload_phys, 0x28);
BOOTINFO_FIELD_AT(payload_size, 0x2C);
BOOTINFO_FIELD_AT(free_lo, 0x30);
BOOTINFO_FIELD_AT(free_hi, 0x34);
BOOTINFO_FIELD_AT(old_sr, 0x38);
BOOTINFO_FIELD_AT(old_vbr, 0x3C);
BOOTINFO_FIELD_AT(old_gbr, 0x40);
BOOTINFO_FIELD_AT(old_mmucr, 0x44);
BOOTINFO_FIELD_AT(old_ccr, 0x48);
BOOTINFO_FIELD_AT(pvr, 0x4C);
BOOTINFO_FIELD_AT(prr, 0x50);
BOOTINFO_FIELD_AT(cmdline, 0x54);
BOOTINFO_FIELD_AT(initrd_start, 0x58);
BOOTINFO_FIELD_AT(initrd_size, 0x5C);
BOOTINFO_FIELD_AT(kernel_src, 0x60);
BOOTINFO_FIELD_AT(kernel_dst, 0x64);
BOOTINFO_FIELD_AT(kernel_size, 0x68);
BOOTINFO_FIELD_AT(kernel_entry, 0x6C);
BOOTINFO_FIELD_AT(zero_page, 0x70);
BOOTINFO_FIELD_AT(reserved, 0x74);
_Static_assert(sizeof(struct bootinfo) == 0x80, "bootinfo の大きさ");

_Static_assert(SCREEN_W * SCREEN_H * 2 == VRAM_BYTES, "VRAM の大きさ");
_Static_assert(LOADER_AREA_P1 == 0x8D800000u && STACK_TOP_P1 == 0x8D87C000u && STAGE_P2 == 0xAD87E000u && BOOTINFO_P2 == 0xAD87F000u &&
                   CMDLINE_P1 == 0x8D87F100u && DUMMY_VECTORS_P2 == 0xAD87C000u,
               "置き場の番地(stage.ld と payload.ld の直書きと一致させる)");


/* カーネルイメージ(kimg)の先頭 256 バイト。本体(vmlinux.bin)が続く */
struct kimg_header {
    u32 magic[2];
    u32 version;
    u32 size; /* 本体の大きさ */
    u32 dst;  /* 本体の最終位置(物理) */
    u32 entry; /* P1 アドレス */
    u32 zero_page; /* 物理 */
    u32 body_sum; /* 本体の 32 bit 語の和。0 は「和なし」 */
    char cmdline[KIMG_CMDLINE_BYTES];
};
#define KIMG_MAGIC0_OFFSET __builtin_offsetof(struct kimg_header, magic[0])
#define KIMG_MAGIC1_OFFSET __builtin_offsetof(struct kimg_header, magic[1])
#define KIMG_VERSION_OFFSET __builtin_offsetof(struct kimg_header, version)
#define KIMG_SIZE_OFFSET __builtin_offsetof(struct kimg_header, size)
#define KIMG_DST_OFFSET __builtin_offsetof(struct kimg_header, dst)
#define KIMG_ENTRY_OFFSET __builtin_offsetof(struct kimg_header, entry)
#define KIMG_ZERO_PAGE_OFFSET __builtin_offsetof(struct kimg_header, zero_page)
#define KIMG_CMDLINE_OFFSET __builtin_offsetof(struct kimg_header, cmdline)
_Static_assert(sizeof(struct kimg_header) == KIMG_HEADER_BYTES, "kimg ヘッダの大きさ");
_Static_assert(KIMG_SIZE_OFFSET == 0x0C && KIMG_DST_OFFSET == 0x10 && KIMG_ENTRY_OFFSET == 0x14 && KIMG_ZERO_PAGE_OFFSET == 0x18 && KIMG_CMDLINE_OFFSET == 0x20,
               "kimg ヘッダの欄の位置(tools/mkkimg.py と一致させる)");

#endif
