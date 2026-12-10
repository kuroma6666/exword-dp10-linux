/* SPDX-License-Identifier: MIT */
/* dp5ld のホスト試験。照合(dp5_gate.h)・大きさの検査(dp5_plan.h)・画面描画(dp5_screen.h)を、実機の外で確かめる。
   照合の入力は偽のメモリ(番地 -> 語の表)。読まれた番地を全部記録して、(1) 読んだ番地が「読む番地の全数」の内側か、(2) ポインタの検査より前に ROM 帯の外・範囲外を読んでいないかを調べる。
   DP10 の値は loader/stage1/dp10_gate.c の版表から取る(値を書き写さない)。 */
#include <stdio.h>
#include <string.h>

#include <dp10/gate.h>

#include "../src/dp5_gate.h"
#include "../src/dp5_plan.h"
#include "../src/dp5_screen.h"

static int n_tests, n_fail;
#define CHECK(c)                                                                          \
    do {                                                                                  \
        n_tests++;                                                                        \
        if (!(c)) {                                                                       \
            n_fail++;                                                                     \
            printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #c);                           \
        }                                                                                 \
    } while (0)

/* ---- 偽のメモリ ---- */
#define MAXW 64
static u32 m_addr[MAXW], m_val[MAXW];
static int m_n;
static u32 rd_log[MAXW * 2];
static int rd_n, rd_unmapped;

static void m_clear(void) { m_n = 0; rd_n = 0; rd_unmapped = 0; }
static void m_set(u32 a, u32 v) {
    int i;
    for (i = 0; i < m_n; i++) {
        if (m_addr[i] == a) { m_val[i] = v; return; }
    }
    m_addr[m_n] = a;
    m_val[m_n++] = v;
}
static u32 fake_rd(u32 a) {
    int i;
    if (rd_n < (int)(sizeof(rd_log) / sizeof(rd_log[0]))) rd_log[rd_n++] = a;
    for (i = 0; i < m_n; i++) {
        if (m_addr[i] == a) return m_val[i];
    }
    rd_unmapped++;
    return 0u;
}

/* XD-A4850 の期待どおりのメモリ */
static void m_dp5(void) {
    int i;
    m_clear();
    m_set(DP5_GATE_PTR_ADDR, DP5_EXP_D);
    for (i = 0; i < 3; i++) m_set(DP5_EXP_D + 4u * (u32)i, dp5_exp_dcode[i]);
    m_set(DP5_EXP_D + 12u, DP5_EXP_T);
    for (i = 0; i < 4; i++) m_set(DP5_EXP_T + 4u * (u32)i, dp5_exp_t4[i]);
    for (i = 0; i < 4; i++) m_set(DP5_A_HDR_ADDR + 4u * (u32)i, dp5_exp_a_hdr[i]);
    for (i = 0; i < 4; i++) m_set(DP5_A_VER_ADDR + 4u * (u32)i, dp5_exp_a_ver[i]);
    m_set(DP5_GATE_PVR_ADDR, DP5_EXP_PVR);
    m_set(DP5_GATE_CVR_ADDR, DP5_EXP_CVR);
    m_set(DP5_GATE_PRR_ADDR, DP5_EXP_PRR);
}

/* 読んでよい番地か(読む番地の全数) */
static int allowed_read(u32 a) {
    u32 i;
    if (a == DP5_GATE_PTR_ADDR || a == DP5_GATE_PVR_ADDR || a == DP5_GATE_CVR_ADDR || a == DP5_GATE_PRR_ADDR) return 1;
    for (i = 0; i < 4; i++) {
        if (a == DP5_EXP_D + 4u * i || a == DP5_EXP_T + 4u * i || a == DP5_A_HDR_ADDR + 4u * i || a == DP5_A_VER_ADDR + 4u * i) return 1;
    }
    return 0;
}

static void test_pass(void) {
    int i;
    m_dp5();
    CHECK(dp5_gate(fake_rd) == DP5_GATE_OK);
    CHECK(rd_n == 20);
    CHECK(rd_unmapped == 0);
    for (i = 0; i < rd_n; i++) CHECK(allowed_read(rd_log[i]));
}

/* DP10 の版表の全行(dp10_ver_table。XD-Y6500 と XD-JTY6030 は OS の像が同じで 1 行)。D が RAM 側(ROM 帯の外)なので、1 回読んだだけで断る */
static void test_dp10(void) {
    u32 r, i;
    for (r = 0; r < DP10_VER_COUNT; r++) {
        const struct dp10_ver *o = &dp10_ver_table[r];
        m_clear();
        m_set(DP5_GATE_PTR_ADDR, o->dispatcher);
        m_set(o->dispatcher + 0u, DP10_DISPATCHER_PROLOGUE_W0);
        m_set(o->dispatcher + 4u, DP10_DISPATCHER_PROLOGUE_W1);
        m_set(o->dispatcher + 8u, DP10_DISPATCHER_PROLOGUE_W2);
        m_set(o->dispatcher + 12u, o->service_table);
        for (i = 0; i < 4; i++) m_set(o->service_table + 4u * i, o->service_table_head[i]);
        m_set(DP5_GATE_PVR_ADDR, 0x10300B00u); /* DP10 の PVR は記録に無い。DP5 と同じ値を入れても断ることを見る */
        CHECK(dp5_gate(fake_rd) == DP5_GATE_D_RANGE);
        CHECK(rd_n == 1);
        CHECK(rd_log[0] == DP5_GATE_PTR_ADDR);
        CHECK(!dp5_ptr16_ok(o->dispatcher));
    }
    CHECK(DP10_VER_COUNT == 1u);
}

/* 各語を 1 ビット変えた値は全て断る。変える対象: 0x74000000 の語、D の 4 語、T の 4 語、A の 8 語、PVR・CVR・PRR */
static void test_bitflips(void) {
    u32 slots[40], ns = 0, s, b, i;
    slots[ns++] = DP5_GATE_PTR_ADDR;
    for (i = 0; i < 4; i++) slots[ns++] = DP5_EXP_D + 4u * i;
    for (i = 0; i < 4; i++) slots[ns++] = DP5_EXP_T + 4u * i;
    for (i = 0; i < 4; i++) slots[ns++] = DP5_A_HDR_ADDR + 4u * i;
    for (i = 0; i < 4; i++) slots[ns++] = DP5_A_VER_ADDR + 4u * i;
    slots[ns++] = DP5_GATE_PVR_ADDR;
    slots[ns++] = DP5_GATE_CVR_ADDR;
    slots[ns++] = DP5_GATE_PRR_ADDR;
    CHECK(ns == 20u);
    for (s = 0; s < ns; s++) {
        for (b = 0; b < 32; b++) {
            u32 orig, why;
            m_dp5();
            orig = fake_rd(slots[s]);
            m_set(slots[s], orig ^ (1u << b));
            rd_n = 0;
            why = dp5_gate(fake_rd);
            CHECK(why != DP5_GATE_OK);
        }
    }
}

static void test_ranges(void) {
    static const u32 bad[] = {0u, 0x7FFFFFFCu, 0x80000001u, 0x80000002u, 0x81FFFFF4u, 0x81FFFFFCu, 0x82000000u, 0x8C52F250u, 0xFFFFFFFCu, 0xFFFFFFFFu, 0xA02F9BB0u};
    u32 i;
    for (i = 0; i < sizeof(bad) / sizeof(bad[0]); i++) {
        m_dp5();
        m_set(DP5_GATE_PTR_ADDR, bad[i]);
        rd_n = 0;
        CHECK(dp5_gate(fake_rd) == DP5_GATE_D_RANGE);
        CHECK(rd_n == 1);
    }
    /* 範囲内で D が違う: ポインタの語だけ読んで断る(D の指す先は読まない) */
    m_dp5();
    m_set(DP5_GATE_PTR_ADDR, 0x81FFFFF0u);
    rd_n = 0;
    CHECK(dp5_gate(fake_rd) == DP5_GATE_D_VALUE);
    CHECK(rd_n == 1);
    /* 範囲の端 */
    CHECK(dp5_ptr16_ok(0x80000000u) && dp5_ptr16_ok(0x81FFFFF0u));
    CHECK(!dp5_ptr16_ok(0x81FFFFF4u) && !dp5_ptr16_ok(0x7FFFFFFCu) && !dp5_ptr16_ok(0x82000000u) && !dp5_ptr16_ok(0x80000001u));
    /* T が範囲外(D は正しい): T の指す先は読まない。読むのは 0x74000000、D の 3 語、D+12 の 5 回だけ */
    {
        static const u32 badt[] = {0x82000000u, 0x8033CFE5u, 0x7FFFFFF0u, 0x8C5AB4C0u, 0u};
        for (i = 0; i < sizeof(badt) / sizeof(badt[0]); i++) {
            u32 j;
            m_dp5();
            m_set(DP5_EXP_D + 12u, badt[i]);
            rd_n = 0;
            CHECK(dp5_gate(fake_rd) == DP5_GATE_T_RANGE);
            CHECK(rd_n == 5);
            for (j = 0; j < (u32)rd_n; j++) CHECK(rd_log[j] == DP5_GATE_PTR_ADDR || (rd_log[j] >= DP5_EXP_D && rd_log[j] <= DP5_EXP_D + 12u));
        }
        /* T が範囲内で違う値 */
        m_dp5();
        m_set(DP5_EXP_D + 12u, 0x81FFFFF0u);
        rd_n = 0;
        CHECK(dp5_gate(fake_rd) == DP5_GATE_T_VALUE);
        CHECK(rd_n == 5);
    }
}

/* 理由コードの順序: 先に外れた項目が返る */
static void test_whys(void) {
    m_dp5();
    m_set(DP5_EXP_D, 0u);
    CHECK(dp5_gate(fake_rd) == DP5_GATE_D_CODE);
    m_dp5();
    m_set(DP5_EXP_T, 0u);
    CHECK(dp5_gate(fake_rd) == DP5_GATE_T_WORDS);
    m_dp5();
    m_set(DP5_A_HDR_ADDR, 0u);
    CHECK(dp5_gate(fake_rd) == DP5_GATE_A_HDR);
    m_dp5();
    m_set(DP5_A_VER_ADDR + 4u, 0u);
    CHECK(dp5_gate(fake_rd) == DP5_GATE_A_VER);
    m_dp5();
    m_set(DP5_GATE_PVR_ADDR, 0u);
    CHECK(dp5_gate(fake_rd) == DP5_GATE_PVR);
    m_dp5();
    m_set(DP5_GATE_CVR_ADDR, 0u);
    CHECK(dp5_gate(fake_rd) == DP5_GATE_CVR);
    m_dp5();
    m_set(DP5_GATE_PRR_ADDR, 0u);
    CHECK(dp5_gate(fake_rd) == DP5_GATE_PRR);
    /* 版だけ違う(OS 02.01 でない): A の版語を変えると断る。ID だけ DP5 でも通らない */
    m_dp5();
    m_set(DP5_A_VER_ADDR + 8u, 0x02000200u);
    CHECK(dp5_gate(fake_rd) == DP5_GATE_A_VER);
}

static void test_size(void) {
    CHECK(DP5_ZIMG_MAX == 0x0012B000u);
    CHECK(dp5_size_ok((int)DP5_ZIMG_MAX));        /* 上限ちょうど */
    CHECK(!dp5_size_ok((int)DP5_ZIMG_MAX + 1));   /* 1 バイト超過 */
    CHECK(!dp5_size_ok((int)DP5_ZIMG_MAX + 4));
    CHECK(dp5_size_ok((int)DP5_ZIMG_MAX - 1));
    CHECK(dp5_size_ok((int)DP5_ZIMG_MIN));        /* 下限ちょうど */
    CHECK(!dp5_size_ok((int)DP5_ZIMG_MIN - 1));
    CHECK(!dp5_size_ok(0));
    CHECK(!dp5_size_ok(-1));
    CHECK(!dp5_size_ok(-2147483647 - 1));
    CHECK(!dp5_size_ok(2147483647));
    CHECK(dp5_size_ok(794656)); /* 実ビルドの zImage */
    /* 上限の zImage の終わり + 展開の末尾の余裕 = stub の手前 */
    CHECK(DP5_ZIMG_PHYS + DP5_ZIMG_MAX + DP5_ZIMG_TAIL == DP5_STUB_PHYS);
    CHECK(DP5_STUB_PHYS + DP5_STUB_MAX <= DP5_BAND_LIMIT_PHYS);
    /* 実ビルドの末尾の実測(_end + ヒープ 0x10000 = 0x8C31B410 + 0x10000)が余裕の内側 */
    CHECK(0x0C32B410u - (DP5_ZIMG_PHYS + 794656u) <= DP5_ZIMG_TAIL);
}

/* 画面描画: VRAM の前後に番兵を置き、範囲外の座標・全 ASCII・行番号の範囲外で番兵が変わらないこと */
#define GUARD 4096
static u16 vbuf[GUARD + DP5_SCREEN_W * DP5_SCREEN_H + GUARD];
static int guards_ok(void) {
    int i;
    for (i = 0; i < GUARD; i++) {
        if (vbuf[i] != 0xDEAD || vbuf[GUARD + DP5_SCREEN_W * DP5_SCREEN_H + i] != 0xDEAD) return 0;
    }
    return 1;
}
static void test_screen(void) {
    volatile u16 *v = vbuf + GUARD;
    int i, ch;
    char s[200];
    for (i = 0; i < (int)(sizeof(vbuf) / sizeof(vbuf[0])); i++) vbuf[i] = 0xDEAD;
    sc_rect(v, 0, 0, DP5_SCREEN_W, DP5_SCREEN_H, 0);
    CHECK(guards_ok());
    sc_rect(v, -100, -100, 10000, 10000, 1);
    sc_rect(v, 500, 300, 100, 100, 2);
    sc_rect(v, -5, -5, 10, 10, 3);
    sc_rect(v, 100000, 5, 3, 3, 3);
    sc_rect(v, 5, 100000, 3, 3, 3);
    sc_rect(v, 0x7FFFFFF0, 0, 100, 100, 3);
    CHECK(guards_ok());
    for (ch = -128; ch < 256; ch++) {
        sc_char(v, -20, -20, 5, (char)ch);
        sc_char(v, 520, 310, 5, (char)ch);
        sc_char(v, 300, 100, 5, (char)ch);
    }
    sc_char(v, 0x7FFFFFF0, 0x7FFFFFF0, 5, 'A');
    CHECK(guards_ok());
    for (i = 0; i < 199; i++) s[i] = (char)('A' + (i % 26));
    s[199] = 0;
    for (i = -5; i < 40; i++) sc_line(v, i, SC_COL_TEXT, s);
    sc_line(v, 1000000, SC_COL_TEXT, s);
    sc_line(v, -1000000, SC_COL_TEXT, "");
    CHECK(guards_ok());
    /* 描いた文字が実際に画素を変える(試験が空振りでないこと) */
    sc_rect(v, 0, 0, DP5_SCREEN_W, DP5_SCREEN_H, 0);
    sc_char(v, 10, 10, SC_COL_OK, 'A');
    {
        int lit = 0;
        for (i = 0; i < DP5_SCREEN_W * DP5_SCREEN_H; i++) lit += (v[i] == SC_COL_OK);
        CHECK(lit > 10);
    }
    /* 最終行の高さが画面に収まる */
    CHECK(4 + SC_MAX_LINES * SC_LINE_H <= DP5_SCREEN_H);
    CHECK(SC_COLS * SC_CHAR_W + 4 <= DP5_SCREEN_W);
}

/* v5: 成功の経路が出す行(見出し、GATE、OPEN、SIZE、READ x2、CLOSE、BYTES、ALL OK、UNCOMPRESSING)が最終行を使い回さずに収まる。
   見出しと最長の行が桁数に収まる。VRAM の P1・P2 の別名が物理と合う */
static void test_v5(void) {
    CHECK(SC_MAX_LINES >= 12);
    CHECK(sizeof("DP5LD LOADER v5 (XD-A4850 only)") - 1 <= SC_COLS);
    CHECK(sizeof("UNCOMPRESSING KERNEL (ABOUT 8 S)") - 1 <= SC_COLS);
    CHECK(DP5_VRAM_P1 == (DP5_VRAM_PHYS | 0x80000000u));
    CHECK(DP5_SCREEN_W == 0x0210u && DP5_SCREEN_H == 0x0140u);
    CHECK((DP5_VRAM_PHYS & 0x1FFFFFFFu) == DP5_VRAM_PHYS && (DP5_VRAM_P2 & 0x1FFFFFFFu) == DP5_VRAM_PHYS); /* 転送元は vram & 0x1FFFFFFF */
    CHECK((DP5_SCREEN_W * DP5_SCREEN_H) % 16u == 0u); /* TCR3 = 幅 x 高さ / 16(16 バイト転送) */
    CHECK(DP5_VRAM_BYTES % 32u == 0u); /* ocbp は 32 バイトの行単位 */
}

int main(void) {
    test_pass();
    test_dp10();
    test_bitflips();
    test_ranges();
    test_whys();
    test_size();
    test_screen();
    test_v5();
    printf("%d checks, %d failed\n", n_tests, n_fail);
    return n_fail ? 1 : 0;
}
