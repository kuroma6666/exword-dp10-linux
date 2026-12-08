/* SPDX-License-Identifier: MIT */
/* dp5ld: DATAPLUS 5(XD-A4850)用の照合付きローダ(アドイン .d01)。
   OS が動いている間(この C):
     1. 二重起動の防止(*arg == 1 なら何もせず -1。OS は戻り値を捨てる)
     2. 照合(dp5_gate.h)。1 つでも外れたら、何も書かずに -2(OS は -2 だけを「終了」と解釈する。-2 以外だと入口を呼び直して固まる。docs/spec/addin-environment.md 4.3 節)
     3. 画面に段階を出す(VRAM 0xAC200000 への描画と、SDK の lcdc_copy_vram と同じ列の LCD 転送。DP10 のローダの画面に、文字の大きさ・行の高さ・色・語をそろえた)
        v4: 実機で画面が出なかった場合の候補ごとに手を足した。(a) 描く前に VRAM の P1 の行を ocbp する (b) 転送のたびに窓(0x2A・0x2B。SDK の lcdc_set_window と同じ値)を書く
        (c) 転送の間だけ SR.IMASK=15 (d) 転送の前に DMAOR の AE・NMIF を 0 にする (e) 保持の間、1/8 ごとに全行を描き直して転送し直す
     4. zImage を OS のファイル API で空き帯(物理 0x0C254000〜)へ読む。大きさが収まらなければ、読む前に -2
     5. SR.IMASK=15、RAM 全体を ocbp、zImage の和を再計算して一致を確かめ、stub を P2 の別名で置いて飛ぶ。ここから先は戻らない(不一致なら IMASK を戻して -2)
   OS を止めた後(stub.S): 周辺の停止、MMU 停止、キャッシュ無効化、zImage の入口へ。画面は書かない。
   書く先はこのファイルの変数とスタック、VRAM、LCD ポート・PORTR・DMAC0 ch3(ここまで add-in だけ。stub は DMAC0 の CHCR3・DMAOR を止めるだけ)、空き帯(zImage・stub)、SR だけ。
   フラッシュ・内蔵ストレージには書かない。書込みの全数は scripts/audit_writes.py が、ビルド成果物から確かめる。 */
#include "dp5_gate.h"
#include "dp5_plan.h"
#include "dp5_screen.h"

extern u32 arch_mask_irq(void);
extern void arch_set_sr(u32 sr);
extern void arch_ocbp_range(u32 addr, u32 nlines);
extern int arch_svc(int a, int b, int c, int n);
extern void arch_goto(u32 addr);
extern void arch_synco(void);
extern const u8 stub_blob_start[], stub_blob_end[];

/* OS のファイル API の番号(SDK libdataplus の file.c と同じ。XD-A4850 で動いた) */
#define N_OPEN 55
#define N_CLOSE 56
#define N_SIZE 58
#define N_READ 60
#define MODE_RD 1 /* FILE_RD。読み取り専用 */
#define CHUNK 0x10000

#define VRAM ((volatile u16 *)DP5_VRAM_P2)
/* 保持の 1 回分(hold)は約 2 秒。DP10 のローダと同じ時間にする。
   1 周 = 12 命令(jsr+arch_synco+rts+ループ本体)で、実機の動画で 1 周 0.4745 µs(約 22 サイクル)と測れた。
   2.0 s / 0.4745 µs = 4.215e6 周 → 4,200,000 周 = 1.99 秒。失敗で OS へ戻る経路は 4 回分(約 8 秒) */
#define HOLD_LOOPS 4200000u
#define HOLD_SLICES 8u /* 保持を等分し、各区間の前に画面を描き直す(v4)。HOLD_LOOPS は割り切れる値 */

static u32 rd32_hw(u32 a) { return *(volatile u32 *)a; }

/* ---- LCD の転送(SDK の lcdc_copy_vram と同じ列。v4 は窓の設定・IMASK・DMAOR のフラグ消しを足した)---- */
static void lcd_cmd(volatile u8 *portr, volatile u16 *lcd, u16 c) {
    *portr = (u8)(*portr & 0xEFu);
    *lcd = c;
    arch_synco();
    *portr = (u8)(*portr | 0x10u);
}
static void lcd_dat(volatile u16 *lcd, u32 v) {
    *lcd = (u16)v;
    arch_synco();
}
static void lcd_flush(void) {
    volatile u8 *portr = (volatile u8 *)0xA405013Cu;
    volatile u16 *lcd = (volatile u16 *)0xB4000000u;
    volatile u32 *dm = (volatile u32 *)0xFE008050u; /* +0 SAR3、+4 DAR3、+8 TCR3、+0xC CHCR3 */
    volatile u16 *dmaor = (volatile u16 *)0xFE008060u;
    u32 w, old_sr;
    old_sr = arch_mask_irq();
    /* 窓: SDK の lcdc_set_window(0, 0, 528, 320)。行は 0x28 から(y に 0x28 を足す。dp5-lcd.md 1.1)。各語は 0〜255 */
    lcd_cmd(portr, lcd, 0x002Au);
    lcd_dat(lcd, 0x00u);
    lcd_dat(lcd, 0x00u);
    lcd_dat(lcd, (DP5_SCREEN_W - 1) >> 8);
    lcd_dat(lcd, (DP5_SCREEN_W - 1) & 0xFFu);
    lcd_cmd(portr, lcd, 0x002Bu);
    lcd_dat(lcd, 0x28u >> 8);
    lcd_dat(lcd, 0x28u & 0xFFu);
    lcd_dat(lcd, (0x28u + DP5_SCREEN_H - 1u) >> 8);
    lcd_dat(lcd, (0x28u + DP5_SCREEN_H - 1u) & 0xFFu);
    lcd_cmd(portr, lcd, 0x002Cu);
    dm[2] = (u32)(DP5_SCREEN_W * DP5_SCREEN_H) >> 4;
    dm[0] = DP5_VRAM_PHYS;
    dm[1] = 0x14000000u;
    *dmaor = (u16)(*dmaor & 0xFFF8u); /* DME、AE、NMIF を 0 に(他のビットは保つ) */
    dm[3] = 0x40101401u;
    *dmaor = (u16)(*dmaor | 1u);
    for (w = 0x00400000u; w != 0u; w--) {
        if (dm[3] & 2u) break;
    }
    arch_set_sr(old_sr);
}

/* ---- 行バッファ ---- */
static int sl;
static char sb[SC_COLS + 1];
static int sn;
/* 出した行の控え(保持の間に描き直すため。v4)。sl が最終行で止まるときは、最終行を上書きする(描画と同じ) */
static char st_txt[SC_MAX_LINES][SC_COLS + 1];
static u16 st_col[SC_MAX_LINES];
static int st_n;

static void s_s(const char *t) {
    while (*t && sn < SC_COLS) sb[sn++] = *t++;
}
static void s_h(u32 v) {
    int i;
    for (i = 7; i >= 0 && sn < SC_COLS; i--) sb[sn++] = "0123456789ABCDEF"[(v >> (4 * i)) & 15u];
}
static void s_d(int v) {
    static const u32 p10[10] = {1000000000u, 100000000u, 10000000u, 1000000u, 100000u, 10000u, 1000u, 100u, 10u, 1u};
    u32 u = (v < 0) ? (u32)(-v) : (u32)v;
    int i, started = 0;
    if (v < 0) s_s("-");
    for (i = 0; i < 10; i++) {
        char dgt = '0';
        while (u >= p10[i]) {
            u -= p10[i];
            dgt++;
        }
        if (dgt != '0' || started || i == 9) {
            started = 1;
            if (sn < SC_COLS) sb[sn++] = dgt;
        }
    }
}
static void s_emit(u16 col) {
    int i;
    sb[sn] = 0;
    for (i = 0; i <= sn; i++) st_txt[sl][i] = sb[i];
    st_col[sl] = col;
    if (sl + 1 > st_n) st_n = sl + 1;
    sc_line(VRAM, sl, col, sb);
    if (sl < SC_MAX_LINES - 1) sl++;
    sn = 0;
    lcd_flush();
}
/* 全行を描き直して転送する(OS が VRAM・LCD を後から上書きしていても戻る)。先に VRAM の P1 の行を書き戻して無効にする */
static void redraw_all(void) {
    int i;
    arch_ocbp_range(DP5_VRAM_P1, DP5_VRAM_BYTES / 32u);
    sc_rect(VRAM, 0, 0, DP5_SCREEN_W, DP5_SCREEN_H, 0);
    for (i = 0; i < st_n; i++) sc_line(VRAM, i, st_col[i], st_txt[i]);
    lcd_flush();
}
static void hold(void) {
    u32 k;
    for (k = 0; k < HOLD_SLICES; k++) {
        volatile u32 n = HOLD_LOOPS / HOLD_SLICES;
        redraw_all();
        while (n--) arch_synco();
    }
}
static void hold_long(void) {
    int i;
    for (i = 0; i < 4; i++) hold();
}

/* zImage 領域(P2)の 32 bit 語の和。大きさが 4 の倍数でないときの端数のバイトも足す */
static u32 zsum(u32 size) {
    volatile const u32 *w = (volatile const u32 *)DP5_ZIMG_P2;
    volatile const u8 *b = (volatile const u8 *)DP5_ZIMG_P2;
    u32 i, s = 0u, nw = size >> 2;
    for (i = 0u; i < nw; i++) s += w[i];
    for (i = nw << 2; i < size; i++) s += (u32)b[i];
    return s;
}

/* 読み込み先の候補(SD のルート、SD・内蔵の追加コンテンツ)。DP10 の実機で開けたのは SD のルートだけ(docs/linux/linux-kernel-load.md 9 節)。DP5 では、先頭の候補で開けた */
struct cand {
    const char *path;
    const char *name;
};
static const struct cand cands[] = {
    {"\\\\crd0\\dp5kern.bin", "A crd0 root"},
    {"\\crd0\\dp5kern.bin", "B crd0 root1"},
    {"\\\\crd0\\casio\\dp5ld\\_content\\dp5kern.bin", "C crd0 cas"},
    {"\\\\crd0\\CASIO\\DP5LD\\_CONTENT\\DP5KERN.BIN", "D crd0 UP"},
    {"\\\\drv0\\casio\\dp5ld\\_content\\dp5kern.bin", "E drv0 cas"},
    {"\\\\drv0\\dp5ld\\_content\\dp5kern.bin", "F drv0 id"},
    {"\\\\drv0\\CASIO\\DP5LD\\_CONTENT\\DP5KERN.BIN", "G drv0 UP"},
    {"\\\\drv0\\DP5LD\\_CONTENT\\DP5KERN.BIN", "H drv0 id UP"},
    /* 配布の ID が DP5LP のとき、OS が置く _content の下は dp5lp になる(v4 で足した。上の C〜H は ID が DP5LD のときの名前) */
    {"\\\\crd0\\casio\\dp5lp\\_content\\dp5kern.bin", "I crd0 lp"},
    {"\\\\crd0\\CASIO\\DP5LP\\_CONTENT\\DP5KERN.BIN", "J crd0 lp UP"},
    {"\\\\drv0\\casio\\dp5lp\\_content\\dp5kern.bin", "K drv0 lp"},
    {"\\\\drv0\\dp5lp\\_content\\dp5kern.bin", "L drv0 lp id"},
    {"\\\\drv0\\CASIO\\DP5LP\\_CONTENT\\DP5KERN.BIN", "M drv0 lp UP"},
    {"\\\\drv0\\DP5LP\\_CONTENT\\DP5KERN.BIN", "N drv0 lp id UP"},
};
#define NCAND ((int)(sizeof(cands) / sizeof(cands[0])))

/* -2: OS が「終了」と解釈する唯一の値。OS へ戻る全経路はこれを返す */
#define OS_RET(code) ((void)(code), -2)

int main(void *arg) {
    int fd = -1, k, size, total, got, want;
    u32 sum, sum2, old_sr, i, slen;
    volatile u32 *dst;
    const u32 *src;

    if (*(long *)arg == 1) return -1;
    if (dp5_gate(rd32_hw) != DP5_GATE_OK) return OS_RET(1); /* 何も書かずに戻る */
    slen = (u32)(stub_blob_end - stub_blob_start);
    if (slen == 0u || slen > DP5_STUB_MAX || (slen & 3u) != 0u) return OS_RET(2);

    arch_ocbp_range(DP5_VRAM_P1, DP5_VRAM_BYTES / 32u);
    sc_rect(VRAM, 0, 0, DP5_SCREEN_W, DP5_SCREEN_H, 0);
    sl = 0;
    sn = 0;
    st_n = 0;
    s_s("DP5LD LOADER v4 (XD-A4850 only)");
    s_emit(SC_COL_TEXT);
    s_s("GATE OK (OS 02.01 2010/07/30)");
    s_emit(SC_COL_OK);

    /* 置き場のキャッシュ行を、OS が動いているうちに掃く(古い写しが読み込み後の内容を隠さないように) */
    arch_ocbp_range(DP5_ZIMG_P1, (DP5_STUB_PHYS + DP5_STUB_MAX - DP5_ZIMG_PHYS) / 32u);

    for (k = 0; k < NCAND; k++) {
        fd = arch_svc((int)cands[k].path, MODE_RD, 0, N_OPEN);
        s_s("OPEN ");
        s_s(cands[k].name);
        s_s(" -> ");
        s_d(fd);
        s_emit(fd >= 0 ? SC_COL_OK : SC_COL_TEXT);
        if (fd >= 0) break;
    }
    if (fd < 0) {
        s_s("OPEN NG: no path opened");
        s_emit(SC_COL_NG);
        s_s("BACK TO OS");
        s_emit(SC_COL_TEXT);
        hold_long();
        return OS_RET(3);
    }
    size = arch_svc(fd, 0, 0, N_SIZE);
    s_s("SIZE ");
    s_d(size);
    s_emit(dp5_size_ok(size) ? SC_COL_OK : SC_COL_NG);
    if (!dp5_size_ok(size)) {
        arch_svc(fd, 0, 0, N_CLOSE);
        s_s("SIZE NG. BACK TO OS");
        s_emit(SC_COL_NG);
        hold_long();
        return OS_RET(4);
    }
    total = 0;
    while (total < size) {
        want = size - total;
        if (want > CHUNK) want = CHUNK;
        got = arch_svc(fd, (int)(DP5_ZIMG_P2 + (u32)total), want, N_READ);
        if (got <= 0) {
            arch_svc(fd, 0, 0, N_CLOSE);
            s_s("READ NG ret ");
            s_d(got);
            s_s(" at ");
            s_d(total);
            s_emit(SC_COL_NG);
            s_s("BACK TO OS");
            s_emit(SC_COL_TEXT);
            hold_long();
            return OS_RET(5);
        }
        total += got;
        /* 512 KiB を越えるごと、と最後に進み具合を出す(DP10 のローダと同じ条件) */
        if ((total & 0x7FFFF) < got || total == size) {
            s_s("READ ");
            s_d(total / 1024);
            s_s("/");
            s_d(size / 1024);
            s_s(" KiB");
            s_emit(SC_COL_TEXT);
        }
    }
    got = arch_svc(fd, 0, 0, N_CLOSE);
    s_s("CLOSE -> ");
    s_d(got);
    s_emit(SC_COL_TEXT);
    sum = zsum((u32)size);
    s_s("BYTES ");
    s_d(total);
    s_s(" SUM ");
    s_h(sum);
    s_emit(SC_COL_INFO);

    /* ここから OS を止める準備。判断(照合・大きさ・読込み)は済んでいる。引き継ぎ直前の行を保つ(DP10 のローダの成功経路と同じ) */
    s_s("ALL OK. JUMP TO KERNEL");
    s_emit(SC_COL_OK);
    s_s("UNCOMPRESSING KERNEL (ABOUT 8 S)");
    s_emit(SC_COL_INFO);
    hold();
    old_sr = arch_mask_irq();
    arch_ocbp_range(DP5_RAM_P1, DP5_RAM_BYTES / 32u);
    sum2 = zsum((u32)size);
    if (sum2 != sum) {
        arch_set_sr(old_sr);
        s_s("VERIFY NG ");
        s_h(sum2);
        s_s(". BACK TO OS");
        s_emit(SC_COL_NG);
        hold_long();
        return OS_RET(6);
    }
    dst = (volatile u32 *)DP5_STUB_P2;
    src = (const u32 *)stub_blob_start;
    for (i = 0u; i < slen / 4u; i++) dst[i] = src[i];
    for (i = 0u; i < slen / 4u; i++) {
        if (dst[i] != src[i]) {
            arch_set_sr(old_sr);
            s_s("STUB COPY NG. BACK TO OS");
            s_emit(SC_COL_NG);
            hold_long();
            return OS_RET(7);
        }
    }
    arch_goto(DP5_STUB_P2);
    return OS_RET(8); /* 到達しない */
}
