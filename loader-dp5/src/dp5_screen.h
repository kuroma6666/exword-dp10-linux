/* SPDX-License-Identifier: MIT */
/* dp5ld の画面描画(VRAM への文字・矩形)。VRAM のポインタを引数に取る純粋な処理で、ホスト試験で範囲外へ書かないことを確かめる。
   画素は RGB565(ビッグエンディアンの 16 bit)、528 x 320。5x7 フォントを 2 倍で描く(1 文字 12 x 14 画素、行の高さ 15)。 */
#ifndef DP5_SCREEN_DRAW_H
#define DP5_SCREEN_DRAW_H

#include "dp5_plan.h"
#include <dp10/font5x7.h>

#define SC_RGB(r, g, b) ((u16)((((r) >> 3) << 11) | (((g) >> 2) << 5) | ((b) >> 3)))
#define SC_COL_TEXT SC_RGB(255, 255, 255)
#define SC_COL_OK SC_RGB(0, 255, 0)
#define SC_COL_NG SC_RGB(255, 64, 64)
#define SC_COL_INFO SC_RGB(255, 255, 0)
#define SC_LINE_H 15
#define SC_MAX_LINES 21
#define SC_CHAR_W 12
#define SC_COLS 43

static inline void sc_px(volatile u16 *v, int x, int y, u16 c) {
    if (x < 0 || y < 0 || x >= DP5_SCREEN_W || y >= DP5_SCREEN_H) return;
    v[y * DP5_SCREEN_W + x] = c;
}

/* 矩形を画面の内側へ切り詰めてから塗る(x+w などの加算が溢れない順に比べる) */
static inline void sc_rect(volatile u16 *v, int x, int y, int w, int h, u16 c) {
    int i, j;
    if (w <= 0 || h <= 0) return;
    if (x < 0) {
        w += x;
        x = 0;
    }
    if (y < 0) {
        h += y;
        y = 0;
    }
    if (w <= 0 || h <= 0 || x >= DP5_SCREEN_W || y >= DP5_SCREEN_H) return;
    if (w > DP5_SCREEN_W - x) w = DP5_SCREEN_W - x;
    if (h > DP5_SCREEN_H - y) h = DP5_SCREEN_H - y;
    for (j = y; j < y + h; j++) {
        for (i = x; i < x + w; i++) v[j * DP5_SCREEN_W + i] = c;
    }
}

static inline void sc_char(volatile u16 *v, int x, int y, u16 c, char ch) {
    int idx = (int)ch - 0x20, col, row;
    if (idx < 0 || idx > 94) idx = '?' - 0x20;
    for (col = 0; col < 5; col++) {
        u8 bits = font5x7[idx][col];
        for (row = 0; row < 7; row++) {
            if (bits & (1u << row)) {
                int px = x + col * 2, py = y + row * 2;
                sc_px(v, px, py, c);
                sc_px(v, px + 1, py, c);
                sc_px(v, px, py + 1, c);
                sc_px(v, px + 1, py + 1, c);
            }
        }
    }
}

/* n 行目(0 起点)に文字列を描く。行は先に黒で塗る。n が範囲外なら最終行へ。 */
static inline void sc_line(volatile u16 *v, int n, u16 c, const char *s) {
    int i, x = 4;
    if (n < 0) n = 0;
    if (n >= SC_MAX_LINES) n = SC_MAX_LINES - 1;
    sc_rect(v, 0, 4 + n * SC_LINE_H, DP5_SCREEN_W, SC_LINE_H, 0);
    for (i = 0; s[i] && i < SC_COLS; i++, x += SC_CHAR_W) sc_char(v, x, 4 + n * SC_LINE_H, c, s[i]);
}

#endif
