/* SPDX-License-Identifier: MIT */
/* DP10 世代の機種・FW 版を、実行時に読むだけで確かめる(書かない。戻り値の構造体と呼び出し側の変数を除く)。
   ローダ(loader/stage1/ldr_gate.h)が使う。値は実機で読んだ事実で、得た手順は載せない。
   規約: インライン asm なし。32 bit の volatile 読みだけ。 */
#ifndef DP10_GATE_H
#define DP10_GATE_H

#include <dp10/addrs.h>

typedef unsigned int dp10_u32;

#define DP10_FOURCC(a, b, c, d) (((dp10_u32)(a) << 24) | ((dp10_u32)(b) << 16) | ((dp10_u32)(c) << 8) | (dp10_u32)(d))

/* ポインタとして受理する RAM(P1)の範囲。ここから最大 0x34 バイト先(FW ヘッダの和)まで読むので、末尾に 64 バイトの余白を取る */
#define DP10_RAM_FIRST P1_ADDR(RAM_PHYS)
#define DP10_RAM_END (DP10_RAM_FIRST + RAM_BYTES)
#define DP10_READ_SPAN_BYTES 0x40u
#define DP10_RAM_LAST_ACCEPTED (DP10_RAM_END - DP10_READ_SPAN_BYTES)

#define DP10_DISPATCHER_PROLOGUE_W0 0xD2024008u
#define DP10_DISPATCHER_PROLOGUE_W1 0x002E402Bu
#define DP10_DISPATCHER_PROLOGUE_W2 0x00090000u

#define DP10_LCDC_LDSA1R_ADDR 0xFE940430u

enum dp10_ver_id { DP10_VER_NONE = 0, DP10_VER_CY761 = 1 };

/* DP10_GATE_NOT_DP10: 旧世代か未知の機種。何もせず戻る */
enum dp10_gate_status { DP10_GATE_OK = 0, DP10_GATE_NOT_DP10 = 1, DP10_GATE_UNKNOWN_VERSION = 2 };

struct dp10_ver {
    dp10_u32 id;
    dp10_u32 dispatcher;
    dp10_u32 service_table;
    dp10_u32 service_table_head[4];
};
extern const struct dp10_ver dp10_ver_table[];
/* 行数は表の定義(dp10_gate.c)で sizeof から導く。ここに数の写しを置かない */

struct dp10_identity {
    dp10_u32 dispatcher;
    dp10_u32 prologue[3];
    dp10_u32 service_table; /* ディスパッチャの末尾の語 */
    dp10_u32 service_table_read; /* service_table が受理範囲で、service_table_head を読んだか */
    dp10_u32 service_table_head[4];
};

static inline dp10_u32 dp10_read32(dp10_u32 a) { return *(volatile dp10_u32 *)a; }

static inline int dp10_is_accepted_ram_addr(dp10_u32 a) {
    return ((a & 3u) == 0u && a >= DP10_RAM_FIRST && a <= DP10_RAM_LAST_ACCEPTED) ? 1 : 0;
}

static inline dp10_u32 dp10_read_dispatcher_entry(void) { return dp10_read32(OS_DISPATCHER_PTR_ADDR); }

/* 版表の引き(完全一致)。一致した行の番号、無ければ DP10_VER_NOT_FOUND */
#define DP10_VER_NOT_FOUND 0xFFFFFFFFu
dp10_u32 dp10_find_version(const struct dp10_identity *id);

/* DP10 形のディスパッチャなら 1 を返し、dispatcher・prologue・service_table を埋める。そうでなければ 0(dispatcher だけ埋まりうる) */
int dp10_read_dispatcher(struct dp10_identity *id);
void dp10_read_service_table_head(struct dp10_identity *id);
/* FW ヘッダ。固定の 2 つのポインタ(A、B)が指す。署名は "CASIODICS06A"、"CASIODICS06B" */
#define DP10_FW_HEADER_A_PTR_ADDR 0x8C60DA98u
#define DP10_FW_HEADER_B_PTR_ADDR 0x8C60DA9Cu
#define DP10_FW_SIG_W0 DP10_FOURCC('C', 'A', 'S', 'I')
#define DP10_FW_SIG_W1 DP10_FOURCC('O', 'D', 'I', 'C')
#define DP10_FW_SIG_W2_A DP10_FOURCC('S', '0', '6', 'A')
#define DP10_FW_SIG_W2_B DP10_FOURCC('S', '0', '6', 'B')

#define DP10_FW_HEADER_MODEL_OFFSET 0x0Cu
#define DP10_FW_HEADER_ID_HEAD_OFFSET 0x10u
#define DP10_FW_HEADER_ID_TAIL_OFFSET 0x14u
#define DP10_FW_HEADER_DATE_OFFSET 0x18u
#define DP10_FW_HEADER_TIME_OFFSET 0x1Cu
#define DP10_FW_HEADER_SUM_OFFSET 0x30u

struct dp10_fw_header {
    dp10_u32 ptr;
    dp10_u32 read; /* ptr が受理範囲(RAM 内・4 の倍数)で、以下の欄を読んだか */
    dp10_u32 sig[3];
    dp10_u32 model;
    dp10_u32 id_head;
    dp10_u32 id_tail;
    dp10_u32 date_bcd;
    dp10_u32 time_bcd;
    dp10_u32 sum;
};

struct dp10_fw_headers {
    struct dp10_fw_header a;
    struct dp10_fw_header b;
};

void dp10_read_fw_header(struct dp10_fw_header *h, dp10_u32 ptr_addr);

/* ディスパッチャ、サービス表の先頭、FW ヘッダを読む(LCDC・OS のサービスには触れない)。
   戻り値は DP10_GATE_NOT_DP10(ディスパッチャが DP10 形でない。以降は読まない)か DP10_GATE_OK。
   版の一致は、表を持つ呼び出し側が判定する */
dp10_u32 dp10_read_identity(struct dp10_identity *id, struct dp10_fw_headers *fw);

#endif
