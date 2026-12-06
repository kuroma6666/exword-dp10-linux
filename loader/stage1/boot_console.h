/* SPDX-License-Identifier: MIT */
#ifndef BOOT_CONSOLE_H
#define BOOT_CONSOLE_H

#include <dp10/font5x7.h>
#include "os_service.h"

#define CON_RGB(r, g, b) ((u16)((((r) >> 3) << 11) | (((g) >> 2) << 5) | ((b) >> 3)))
#define CON_COL_TEXT CON_RGB(255, 255, 255)
#define CON_COL_OK CON_RGB(0, 255, 0)
#define CON_COL_NG CON_RGB(255, 64, 64)
#define CON_COL_INFO CON_RGB(255, 255, 0)
#define CON_LINE_H 15
#define CON_MAX_LINES 21
#define CON_BUF_BYTES 44

/* 1 行ぶんの文字を con_buf にためて、con_flush_line で描く。con_line は次に描く行 */
extern int con_line;
extern char con_buf[CON_BUF_BYTES];
extern int con_len;

void con_fill_rect(int x, int y, int w, int h, u16 c);
void con_draw_char(int x, int y, u16 c, char ch);
void con_puts(const char *t);
void con_put_hex32(u32 v);
void con_put_dec(int v);
void con_flush_line(u16 c);
void con_hold(void);
void con_hold_long(void);

#endif
