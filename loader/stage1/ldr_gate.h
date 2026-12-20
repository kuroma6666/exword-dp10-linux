/* SPDX-License-Identifier: MIT */
/* ローダ(dp10ldh)の機種・FW 版の照合。読むだけで、書かない(ローダ自身のスタックの変数を除く)。
   読む物と版の表の値の一覧は docs/linux/linux-kernel-load.md 9.1。
   LCDC に触れる例外は、版が不明なときの 1 行表示の前の LDSA1R 1 語だけ(loader.c の ldr_gate_fail)。
   新しい版を許すときは、表に行を足す(実行時に飛ばす手段は置かない)。
   行を足す条件は、借りる R4 帯がその版で安全と確かめられていること。 */
#ifndef LDR_GATE_H
#define LDR_GATE_H

#include <dp10/gate.h>

/* FW ヘッダの ID の後半(+0x14)は、先頭 1 バイトだけ比べる。残り 3 バイトは実機の記録が無い */
#define LDR_ID_TAIL_FIRST_BYTE_MASK 0xFF000000u

#define LDR_VER_CY761 1u
#define LDR_CY761_FW_A_MODEL DP10_FOURCC('C', '7', '6', '1')
#define LDR_CY761_FW_A_ID_HEAD DP10_FOURCC('C', 'Y', '7', '6')
#define LDR_CY761_FW_A_ID_TAIL DP10_FOURCC('1', 0, 0, 0)
#define LDR_CY761_FW_A_SUM 0x0EF55687u
#define LDR_CY761_FW_B_MODEL DP10_FOURCC('C', '7', '6', '1')
#define LDR_CY761_FW_B_ID_HEAD DP10_FOURCC('C', 'Y', '7', '6')
#define LDR_CY761_FW_B_ID_TAIL DP10_FOURCC('1', 0, 0, 0)
#define LDR_CY761_FW_B_DATE_BCD 0x20151226u /* 2015-12-26 */
#define LDR_CY761_FW_B_TIME_BCD 0x18311600u /* 18:31:16。末尾 1 バイトは 0 */
#define LDR_CY761_FW_B_SUM 0x10B0B84Eu
#define LDR_CY761_VRAM_P2 0xACA00000u
#define LDR_CY761_R4_LO 0x0E500000u
#define LDR_CY761_R4_HI 0x0FF80000u
#define LDR_CY761_KERN_P1 0x8C000000u
#define LDR_CY761_KERN_SIZE 0x00800000u
#define LDR_CY761_R1_LO 0x0D800000u
#define LDR_CY761_R1_SIZE 0x00080000u

/* CY762 の OS 像は CY761 と同じなので、FW ヘッダの欄で区別する。FW_A_SUM も同じ値になる */
#define LDR_VER_CY762 2u
#define LDR_CY762_FW_A_MODEL DP10_FOURCC('C', '7', '6', '2')
#define LDR_CY762_FW_A_ID_HEAD DP10_FOURCC('C', 'Y', '7', '6')
#define LDR_CY762_FW_A_ID_TAIL DP10_FOURCC('2', 0, 0, 0)
#define LDR_CY762_FW_A_SUM 0x0EF55687u
#define LDR_CY762_FW_B_MODEL DP10_FOURCC('C', '7', '6', '2')
#define LDR_CY762_FW_B_ID_HEAD DP10_FOURCC('C', 'Y', '7', '6')
#define LDR_CY762_FW_B_ID_TAIL DP10_FOURCC('2', 0, 0, 0)
#define LDR_CY762_FW_B_DATE_BCD 0x20160601u /* 2016-06-01 */
#define LDR_CY762_FW_B_TIME_BCD 0x13371800u /* 13:37:18。末尾 1 バイトは 0 */
#define LDR_CY762_FW_B_SUM 0x10B1C305u
#define LDR_CY762_VRAM_P2 0xACA00000u
#define LDR_CY762_R4_LO 0x0E500000u
#define LDR_CY762_R4_HI 0x0FF80000u
#define LDR_CY762_KERN_P1 0x8C000000u
#define LDR_CY762_KERN_SIZE 0x00800000u
#define LDR_CY762_R1_LO 0x0D800000u
#define LDR_CY762_R1_SIZE 0x00080000u

struct ldr_ver {
    dp10_u32 id; /* LDR_VER_*。bootinfo.reserved[0] へ渡す */
    dp10_u32 os_ver_id; /* dp10_ver_table の id */
    dp10_u32 fw_a_model, fw_a_id_head, fw_a_id_tail, fw_a_id_tail_mask, fw_a_sum;
    dp10_u32 fw_b_model, fw_b_id_head, fw_b_id_tail, fw_b_id_tail_mask, fw_b_date_bcd, fw_b_time_bcd, fw_b_sum;
    /* ローダが使う資源(この版の値)。コードの定数との一致は loader.c の静的検査で確かめる */
    dp10_u32 vram_p2;
    dp10_u32 r4_lo, r4_hi;
    dp10_u32 kern_p1, kern_size;
    dp10_u32 r1_lo, r1_size;
    unsigned char n_open, n_close, n_size, n_read, n_refresh;
    const char *r4_basis;
};

/* 表の行数の期待値。実際の走査は ldr_gate.c で sizeof から導き、食い違えば静的検査で止まる。
   行を足すときはここを増やし、loader.c の LDR_CHK_ROW にも足す(そちらの静的検査でも止まる) */
#define LDR_VER_COUNT 2u

/* 一致する行を返す(無ければ 0)。*status に DP10_GATE_OK、DP10_GATE_NOT_DP10、DP10_GATE_UNKNOWN_VERSION のどれかを入れる。
   id と fw は呼び出し側の領域で、一致しないときの表示(ディスパッチャ、サービス表、FW ヘッダ B の和)に使う */
const struct ldr_ver *ldr_gate(dp10_u32 *status, struct dp10_identity *id, struct dp10_fw_headers *fw);

#endif
