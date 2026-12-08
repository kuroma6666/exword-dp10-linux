/* SPDX-License-Identifier: MIT */
/* dp5ld の機種・FW 版の照合。読むだけで書かない。
   読む番地は、ポインタの検査(4 の倍数・ROM 帯 0x80000000〜0x81FFFFFF の内側)を通ってからだけ。
   読み方は関数ポインタ rd で渡す(実機は volatile の 32 bit 読み、ホスト試験は偽のメモリ)。
   読む番地の全数: 0x74000000(add-in の DATA 窓の先頭。OS のサービス呼び出し口のポインタ D)、D から 16 バイト、D の末尾の語が指す表 T から 16 バイト、
   0x80260000 から 16 バイトと 0x80260030 から 16 バイト(FW ヘッダ)、PVR(0xFF000030)・CVR(0xFF000040)・PRR(0xFF000044)。
   期待値は XD-A4850(OS 02.01)の 1 版だけ。この照合を通って、実機で起動した。期待値の語のほかに ROM の内容は持たない。
   1 つでも外れたら DP5_GATE_OK 以外を返す。呼び出し側は何も書かずに OS へ戻る(戻り値 -2)。 */
#ifndef DP5_GATE_H
#define DP5_GATE_H

#include "dp5_plan.h"

#define DP5_GATE_PTR_ADDR 0x74000000u
#define DP5_ROM_LO 0x80000000u
#define DP5_ROM_END 0x82000000u /* 含まない。ROM 帯は 32 MiB */
#define DP5_GATE_PVR_ADDR 0xFF000030u
#define DP5_GATE_CVR_ADDR 0xFF000040u
#define DP5_GATE_PRR_ADDR 0xFF000044u

#define DP5_EXP_D 0x802F9BB0u
#define DP5_EXP_T 0x8033CFE4u
#define DP5_A_HDR_ADDR 0x80260000u
#define DP5_A_VER_ADDR 0x80260030u
#define DP5_EXP_PVR 0x10300B00u
#define DP5_EXP_CVR 0x43440110u
#define DP5_EXP_PRR 0x00002C00u

enum dp5_gate_why {
    DP5_GATE_OK = 0,
    DP5_GATE_D_RANGE = 1,  /* *(0x74000000) が 4 の倍数でない、または D から 16 バイトが ROM 帯に収まらない(以後、何も読まない) */
    DP5_GATE_D_VALUE = 2,  /* D が 0x802F9BB0 でない */
    DP5_GATE_D_CODE = 3,   /* D の先頭 12 バイト(ディスパッチャの命令列)が違う */
    DP5_GATE_T_RANGE = 4,  /* D+12 の語(表 T の番地)が範囲外 */
    DP5_GATE_T_VALUE = 5,  /* T が 0x8033CFE4 でない */
    DP5_GATE_T_WORDS = 6,  /* T の先頭 4 語が違う */
    DP5_GATE_A_HDR = 7,    /* 0x80260000 の 16 バイト(CASIODICS04AC120)が違う */
    DP5_GATE_A_VER = 8,    /* 0x80260030 の 16 バイト(日時と版の語)が違う */
    DP5_GATE_PVR = 9,
    DP5_GATE_CVR = 10,
    DP5_GATE_PRR = 11
};

typedef u32 (*dp5_rd_fn)(u32 addr);

/* 4 の倍数で、先頭から 16 バイトが ROM 帯に収まる */
static inline int dp5_ptr16_ok(u32 p) {
    return ((p & 3u) == 0u && p >= DP5_ROM_LO && p <= DP5_ROM_END - 16u) ? 1 : 0;
}

static const u32 dp5_exp_dcode[3] = {0xD2024008u, 0x002E402Bu, 0x00090000u};
static const u32 dp5_exp_t4[4] = {0x802F6E1Au, 0x802F6E56u, 0x802F6CC8u, 0x802F6DE0u};
static const u32 dp5_exp_a_hdr[4] = {0x43415349u, 0x4F444943u, 0x53303441u, 0x43313230u}; /* "CASIODICS04AC120" */
static const u32 dp5_exp_a_ver[4] = {0x20100730u, 0x09540800u, 0x02010201u, 0x80260080u};

static inline u32 dp5_gate(dp5_rd_fn rd) {
    u32 d, t, i;
    d = rd(DP5_GATE_PTR_ADDR);
    if (!dp5_ptr16_ok(d)) return DP5_GATE_D_RANGE;
    if (d != DP5_EXP_D) return DP5_GATE_D_VALUE;
    for (i = 0u; i < 3u; i++) {
        if (rd(d + 4u * i) != dp5_exp_dcode[i]) return DP5_GATE_D_CODE;
    }
    t = rd(d + 12u);
    if (!dp5_ptr16_ok(t)) return DP5_GATE_T_RANGE;
    if (t != DP5_EXP_T) return DP5_GATE_T_VALUE;
    for (i = 0u; i < 4u; i++) {
        if (rd(t + 4u * i) != dp5_exp_t4[i]) return DP5_GATE_T_WORDS;
    }
    for (i = 0u; i < 4u; i++) {
        if (rd(DP5_A_HDR_ADDR + 4u * i) != dp5_exp_a_hdr[i]) return DP5_GATE_A_HDR;
    }
    for (i = 0u; i < 4u; i++) {
        if (rd(DP5_A_VER_ADDR + 4u * i) != dp5_exp_a_ver[i]) return DP5_GATE_A_VER;
    }
    if (rd(DP5_GATE_PVR_ADDR) != DP5_EXP_PVR) return DP5_GATE_PVR;
    if (rd(DP5_GATE_CVR_ADDR) != DP5_EXP_CVR) return DP5_GATE_CVR;
    if (rd(DP5_GATE_PRR_ADDR) != DP5_EXP_PRR) return DP5_GATE_PRR;
    return DP5_GATE_OK;
}

#endif
