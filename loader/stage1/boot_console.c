/* SPDX-License-Identifier: MIT */
#include "boot_console.h"

#ifndef CON_HOLD_LOOPS
#define CON_HOLD_LOOPS 16000000u
#endif

int con_line;
char con_buf[CON_BUF_BYTES];
int con_len;

void con_fill_rect(int x, int y, int w, int h, u16 c) {
    volatile u16 *v = (volatile u16 *)VRAM_P2;
    int i, j;
    for (j = y; j < y + h; j++) {
        for (i = x; i < x + w; i++) v[j * SCREEN_W + i] = c;
    }
}
void con_draw_char(int x, int y, u16 c, char ch) {
    volatile u16 *v = (volatile u16 *)VRAM_P2;
    int idx = (int)ch - 0x20, col, row;
    if (idx < 0 || idx > 94) idx = '?' - 0x20;
    for (col = 0; col < 5; col++) {
        u8 bits = font5x7[idx][col];
        for (row = 0; row < 7; row++) {
            if (bits & (1u << row)) {
                int px = x + col * 2, py = y + row * 2;
                v[py * SCREEN_W + px] = c;
                v[py * SCREEN_W + px + 1] = c;
                v[(py + 1) * SCREEN_W + px] = c;
                v[(py + 1) * SCREEN_W + px + 1] = c;
            }
        }
    }
}
void con_puts(const char *t) {
    while (*t && con_len < (int)sizeof(con_buf) - 1) con_buf[con_len++] = *t++;
}
void con_put_hex32(u32 v) {
    int i;
    for (i = 7; i >= 0; i--) {
        if (con_len < (int)sizeof(con_buf) - 1) con_buf[con_len++] = "0123456789ABCDEF"[(v >> (4 * i)) & 15u];
    }
}
void con_put_dec(int v) {
    char t[12];
    int n = 0;
    u32 u = (v < 0) ? (u32)(-v) : (u32)v;
    if (v < 0) con_puts("-");
    if (u == 0) t[n++] = '0';
    while (u) {
        t[n++] = (char)('0' + u % 10u);
        u /= 10u;
    }
    while (n && con_len < (int)sizeof(con_buf) - 1) con_buf[con_len++] = t[--n];
}
void con_flush_line(u16 c) {
    int i, x = 4;
    if (con_line >= CON_MAX_LINES) {
        con_line = CON_MAX_LINES - 1;
        con_fill_rect(0, 4 + con_line * CON_LINE_H, SCREEN_W, CON_LINE_H, 0);
    }
    for (i = 0; i < con_len; i++, x += 12) con_draw_char(x, 4 + con_line * CON_LINE_H, c, con_buf[i]);
    con_line++;
    con_len = 0;
    os_refresh_full_screen();
}
void con_hold(void) {
    volatile u32 n = CON_HOLD_LOOPS;
    while (n--) __asm__ volatile("nop");
}
void con_hold_long(void) {
    int i;
    for (i = 0; i < 4; i++) con_hold();
}
