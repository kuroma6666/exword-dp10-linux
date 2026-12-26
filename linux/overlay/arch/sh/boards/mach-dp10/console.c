// SPDX-License-Identifier: GPL-2.0-only
/*
 * CASIO EX-word DP10 early (boot) console: draws text straight into the frame buffer.
 *
 * It writes through the uncached P2 alias, so it works before paging_init() and needs no cache
 * maintenance. It does not scroll: past the last row the cursor wraps to the top and the next
 * row is cleared in advance. CON_BOOT: it is dropped when fbcon registers.
 */
#include <linux/console.h>
#include <linux/font.h>
#include <linux/init.h>
#include <linux/io.h>
#include <linux/printk.h>
#include <linux/spinlock.h>
#include <linux/string.h>
#include "dp10.h"

#define COLS		(DP10_LCD_W / 8)
#define ROWS		(DP10_LCD_H / 8)
#define FG		0xffff
#define BG		0x0000

static const struct font_desc *font;
static unsigned int cur_x, cur_y;
/* Serialises cursor and drawing; skipped while an oops is in progress, as in lcd.c. */
static DEFINE_RAW_SPINLOCK(dp10_con_lock);

static u16 __iomem *vram(void)
{
	return (u16 __iomem *)DP10_VRAM_P2;
}

static void clear_row(unsigned int row)
{
	u16 __iomem *p = vram() + row * 8 * DP10_LCD_W;
	unsigned int i;

	for (i = 0; i < 8 * DP10_LCD_W; i++)
		__raw_writew(BG, p + i);
}

static void draw_char(unsigned int col, unsigned int row, unsigned char ch)
{
	const unsigned char *glyph = (const unsigned char *)font->data + ch * 8;
	u16 __iomem *p = vram() + row * 8 * DP10_LCD_W + col * 8;
	unsigned int y, x;

	for (y = 0; y < 8; y++, p += DP10_LCD_W) {
		unsigned char bits = glyph[y];

		for (x = 0; x < 8; x++)
			__raw_writew((bits & (0x80 >> x)) ? FG : BG, p + x);
	}
}

static void newline(void)
{
	cur_x = 0;
	cur_y = (cur_y + 1) % ROWS;
	clear_row((cur_y + 1) % ROWS);
}

static void put_char(unsigned char ch)
{
	if (cur_x >= COLS)
		newline();
	draw_char(cur_x++, cur_y, ch);
}

static void dp10_con_write(struct console *con, const char *s, unsigned int n)
{
	unsigned long flags;
	bool bypass = oops_in_progress;
	unsigned int i;

	if (bypass)
		local_irq_save(flags);
	else
		raw_spin_lock_irqsave(&dp10_con_lock, flags);
	for (i = 0; i < n; i++) {
		unsigned char ch = s[i];

		if (ch == '\n') {
			newline();
		} else if (ch == '\r') {
			cur_x = 0;
		} else if (ch == '\t') {
			/* Pad to a multiple-of-8 column or the end of the row; wrap first if already there. */
			do {
				put_char(' ');
			} while (cur_x % 8 && cur_x < COLS);
		} else if (ch == '\b') {
			if (cur_x)
				cur_x--;
		} else if (ch < 0x20 || ch == 0x7f) {
			/* Drop other control characters: the font has symbols for them, but they are not text. */
			continue;
		} else {
			put_char(ch);
		}
	}
	dp10_lcd_refresh();
	if (bypass)
		local_irq_restore(flags);
	else
		raw_spin_unlock_irqrestore(&dp10_con_lock, flags);
}

static struct console dp10_boot_console = {
	.name	= "dp10boot",
	.write	= dp10_con_write,
	.flags	= CON_PRINTBUFFER | CON_BOOT,
	.index	= -1,
};

void __init dp10_early_console_init(void)
{
	unsigned int row;

	font = find_font("VGA8x8");
	/* draw_char() assumes 8x8 glyphs for every byte value; refuse anything else. */
	if (!font || !font->data || font->width != 8 || font->height != 8 ||
	    font->charcount < 256)
		return;
	for (row = 0; row < ROWS; row++)
		clear_row(row);
	register_console(&dp10_boot_console);
}
