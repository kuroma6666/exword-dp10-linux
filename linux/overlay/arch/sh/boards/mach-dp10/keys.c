// SPDX-License-Identifier: GPL-2.0-only
/*
 * CASIO EX-word DP10 (XD-Y6500; also checked on XD-JTY6030) key scanner.
 *
 * The scanner walks the key matrix by itself and delivers snapshots, so the driver does no
 * software debounce. By default it polls the six result words every 20 ms, exactly as
 * before: the scanner interrupt acknowledgement is not solved on hardware
 * (docs/linux/linux-hw-notes.md 4.2).
 *
 * CONFIG_DP10_KEY_IRQ (default off, experimental, not confirmed on hardware) instead takes
 * key changes from the scanner interrupt, with a slow fallback poll. An earlier
 * interrupt-driven build hung on the first key press on hardware, possibly because its
 * acknowledgement wrote only the flag register's high byte and never cleared the low-byte
 * flags, leaving a level request asserted. The experimental path clears the low-byte
 * flags it read (write-1-to-clear) on every scan; whether that is sufficient on hardware,
 * and what registers 0x0e/0x16/0x18 do for the interrupt path, is still unconfirmed.
 * The "symbol" key is a layer key: KEY_FN is reported and, while it is held, the keys in
 * symbol_layer[] send their second code.
 */
#include <linux/delay.h>
#include <linux/init.h>
#ifdef CONFIG_DP10_KEY_IRQ
#include <linux/interrupt.h>
#endif
#include <linux/input.h>
#include <linux/io.h>
#include <linux/jiffies.h>
#include <linux/minmax.h>
#include <linux/platform_device.h>
#include <linux/slab.h>
#ifdef CONFIG_DP10_KEY_IRQ
#include <linux/spinlock.h>
#endif
#include <linux/string.h>
#include <linux/timer.h>
#include "dp10.h"

#define KY_WORDS	6
#define KY_IDS		(KY_WORDS * 16)
/* id = word * 16 + bit, bit = column + 8 * (row & 1), word = row / 2 */
#define KID(col, row)	((((row) >> 1) * 16) + (((row) & 1) * 8) + (col))
#define KY_SYMBOL	KID(3, 8)

#define KY_REG(off)	((void __iomem *)(DP10_KEY_BASE + (off)))
#define KY_CTRL		0x0c
#define KY_CTRL_RESET	0x0000
#define KY_CTRL_ENABLE	0x8000
#define KY_FLAG		0x14
#define KY_FLAG_CLEAR_LOW	0x00ff
#define KY_FLAG_ACK	0x7e00
#define POLL_MS		20
#ifdef CONFIG_DP10_KEY_IRQ
#define KY_IRQ		95	/* INTEVT 0xbe0 >> 5, registered as KEY in setup-dp10.c */
#define FALLBACK_POLL_MS	500	/* safety net while interrupt-driven */
#define KY_STORM_LIMIT	100	/* changeless interrupts before giving up */
#define KY_SERVICE_PASSES	8	/* bound on re-reads after acknowledging */
#endif

static const unsigned short dp10_keymap[KY_IDS] = {
	[KID(0, 0)] = KEY_POWER,
	/* row 1: roles unknown, the function keys are placeholders */
	[KID(1, 1)] = KEY_F1, [KID(2, 1)] = KEY_F2, [KID(3, 1)] = KEY_F3, [KID(4, 1)] = KEY_F4,
	[KID(5, 1)] = KEY_F5, [KID(6, 1)] = KEY_F8, [KID(7, 1)] = KEY_F6,
	[KID(1, 2)] = KEY_F7,
	[KID(1, 3)] = KEY_Q, [KID(2, 3)] = KEY_W, [KID(3, 3)] = KEY_A, [KID(4, 3)] = KEY_LEFTSHIFT,
	[KID(5, 3)] = KEY_Z, [KID(6, 3)] = KEY_TAB, [KID(7, 3)] = KEY_PAGEUP,
	[KID(1, 4)] = KEY_E, [KID(2, 4)] = KEY_S, [KID(3, 4)] = KEY_D, [KID(4, 4)] = KEY_X,
	[KID(5, 4)] = KEY_LEFTCTRL, [KID(7, 4)] = KEY_PAGEDOWN,
	[KID(1, 5)] = KEY_R, [KID(2, 5)] = KEY_T, [KID(3, 5)] = KEY_F, [KID(4, 5)] = KEY_C,
	[KID(5, 5)] = KEY_V, [KID(6, 5)] = KEY_ESC, [KID(7, 5)] = KEY_B,
	[KID(1, 6)] = KEY_U, [KID(2, 6)] = KEY_I, [KID(3, 6)] = KEY_J, [KID(4, 6)] = KEY_N,
	[KID(5, 6)] = KEY_H, [KID(6, 6)] = KEY_ENTER, [KID(7, 6)] = KEY_DOWN,
	[KID(1, 7)] = KEY_O, [KID(2, 7)] = KEY_K, [KID(3, 7)] = KEY_M, [KID(4, 7)] = KEY_Y,
	[KID(5, 7)] = KEY_G, [KID(6, 7)] = KEY_UP, [KID(7, 7)] = KEY_LEFT,
	[KID(1, 8)] = KEY_P, [KID(2, 8)] = KEY_L, [KID(3, 8)] = KEY_FN,
	[KID(4, 8)] = KEY_BACKSPACE, [KID(5, 8)] = KEY_SPACE, [KID(6, 8)] = KEY_SPACE,
	[KID(7, 8)] = KEY_RIGHT,
};

static const struct { unsigned short base, alt; } symbol_layer[] = {
	{ KEY_Q, KEY_1 }, { KEY_W, KEY_2 }, { KEY_E, KEY_3 }, { KEY_R, KEY_4 }, { KEY_T, KEY_5 },
	{ KEY_Y, KEY_6 }, { KEY_U, KEY_7 }, { KEY_I, KEY_8 }, { KEY_O, KEY_9 }, { KEY_P, KEY_0 },
	{ KEY_A, KEY_MINUS }, { KEY_S, KEY_EQUAL }, { KEY_D, KEY_LEFTBRACE },
	{ KEY_F, KEY_RIGHTBRACE }, { KEY_G, KEY_SEMICOLON }, { KEY_H, KEY_APOSTROPHE },
	{ KEY_J, KEY_BACKSLASH }, { KEY_K, KEY_GRAVE },
	{ KEY_Z, KEY_COMMA }, { KEY_X, KEY_DOT }, { KEY_C, KEY_SLASH }, { KEY_B, KEY_SPACE },
};

struct dp10_keys {
	struct input_dev *input;
	struct timer_list poll;
	unsigned short keymap[KY_IDS];
	unsigned short reported_code[KY_IDS];
	/* holders per code: KEY_SPACE is on two keys and in the symbol layer */
	u8 code_holders[KEY_CNT];
	u16 prev_words[KY_WORDS];
	bool symbol_held;
#ifdef CONFIG_DP10_KEY_IRQ
	bool irq_ok;		/* guarded by lock */
	unsigned int storm;	/* consecutive interrupts with no key change */
	spinlock_t lock;	/* serialises interrupt vs fallback poll */
#endif
};

static unsigned short symbol_code(unsigned short base)
{
	int i;

	for (i = 0; i < ARRAY_SIZE(symbol_layer); i++)
		if (symbol_layer[i].base == base)
			return symbol_layer[i].alt;
	return base;
}

static void dp10_key_change(struct dp10_keys *dk, unsigned int id, bool pressed)
{
	unsigned short code;

	if (pressed) {
		code = dk->keymap[id];
		if (!code)
			return;
		if (id == KY_SYMBOL)
			dk->symbol_held = true;
		else if (dk->symbol_held)
			code = symbol_code(code);
		dk->reported_code[id] = code;
	} else {
		code = dk->reported_code[id];
		if (!code)
			return;	/* held at boot, or unmapped */
		dk->reported_code[id] = 0;
		if (id == KY_SYMBOL)
			dk->symbol_held = false;
	}
	input_event(dk->input, EV_MSC, MSC_SCAN, id);
	/*
	 * Report a release only when the last holder of the code lets go, so
	 * releasing one KEY_SPACE key does not release the other. Presses are
	 * always reported: the input core drops a repeated press, and it may
	 * have released the code by itself (keymap change, inhibit).
	 */
	if (pressed) {
		dk->code_holders[code]++;
		input_report_key(dk->input, code, true);
	} else if (--dk->code_holders[code] == 0) {
		input_report_key(dk->input, code, false);
	}
}

#ifdef CONFIG_DP10_KEY_IRQ
static bool dp10_keys_scan(struct dp10_keys *dk, const u16 *now)
#else
static void dp10_keys_scan(struct dp10_keys *dk, const u16 *now)
#endif
{
	u16 diff;
	unsigned int k, b;
#ifdef CONFIG_DP10_KEY_IRQ
	bool changed = false;
#endif

	/* the layer key first, so that it applies to keys that change in the same scan */
	diff = (now[KY_SYMBOL >> 4] ^ dk->prev_words[KY_SYMBOL >> 4]) & BIT(KY_SYMBOL & 15);
	if (diff)
		dp10_key_change(dk, KY_SYMBOL, now[KY_SYMBOL >> 4] & BIT(KY_SYMBOL & 15));

	for (k = 0; k < KY_WORDS; k++) {
		diff = now[k] ^ dk->prev_words[k];
#ifdef CONFIG_DP10_KEY_IRQ
		if (diff)
			changed = true;
#endif
		for (b = 0; diff; b++, diff >>= 1) {
			unsigned int id = k * 16 + b;

			if ((diff & 1) && id != KY_SYMBOL)
				dp10_key_change(dk, id, now[k] & BIT(b));
		}
		dk->prev_words[k] = now[k];
	}
	input_sync(dk->input);
#ifdef CONFIG_DP10_KEY_IRQ
	return changed;
#endif
}

#ifdef CONFIG_DP10_KEY_IRQ
/*
 * Read the six result words, acknowledge the scanner flags, and report
 * changes. The acknowledgement clears the low-byte flags that were set
 * (write-1-to-clear) in addition to the high-byte value the polling
 * driver always wrote; without the low byte a level interrupt request
 * would stay asserted.
 *
 * Order matters, and neither order is race-free on its own:
 *  - Reading the words before acknowledging means a change that lands
 *    between the read and the acknowledgement has its flag cleared by
 *    that acknowledgement. The re-read pass after the acknowledgement
 *    catches it, because the result words themselves still show it.
 *  - Acknowledging first would lose the flag for a change whose words
 *    are not yet visible to the following read.
 * So each pass reads, acknowledges exactly the low-byte flags it saw
 * (never flags that arrived after the flag read), and repeats until a
 * whole pass sees no change. The pass count is bounded so a scanner
 * that keeps changing (or a flag that never drops) cannot livelock the
 * interrupt handler; anything left over is picked up by the fallback
 * poll, and a request that never drops is handled by the storm limit.
 *
 * Returns true if any pass reported a key change. Caller must not hold
 * dk->lock; this takes it, serialising the interrupt handler against
 * the fallback poll so prev_words/reported_code cannot be torn.
 */
static bool dp10_keys_service(struct dp10_keys *dk)
{
	u16 now[KY_WORDS];
	unsigned int k;
	bool changed = false;
	unsigned long flags;
	int pass;

	spin_lock_irqsave(&dk->lock, flags);
	for (pass = 0; pass < KY_SERVICE_PASSES; pass++) {
		u16 flag;

		for (k = 0; k < KY_WORDS; k++)
			now[k] = __raw_readw(KY_REG(2 * k));
		flag = __raw_readw(KY_REG(KY_FLAG));
		__raw_writew(KY_FLAG_ACK | (flag & KY_FLAG_CLEAR_LOW),
			     KY_REG(KY_FLAG));
		/* Always re-read at least once after acknowledging: a change
		 * between the word read and the flag read is in the flag that
		 * was just cleared but not in the words just scanned, so a
		 * changeless first pass does not prove nothing happened. */
		if (dp10_keys_scan(dk, now))
			changed = true;
		else if (pass)
			break;
	}
	spin_unlock_irqrestore(&dk->lock, flags);
	return changed;
}

static irqreturn_t dp10_keys_irq(int irq, void *dev_id)
{
	struct dp10_keys *dk = dev_id;
	bool give_up = false;
	unsigned long flags;

	if (dp10_keys_service(dk)) {
		spin_lock_irqsave(&dk->lock, flags);
		dk->storm = 0;
		spin_unlock_irqrestore(&dk->lock, flags);
	} else {
		spin_lock_irqsave(&dk->lock, flags);
		if (dk->irq_ok && ++dk->storm >= KY_STORM_LIMIT) {
			dk->irq_ok = false;
			give_up = true;
		}
		spin_unlock_irqrestore(&dk->lock, flags);
	}
	if (give_up) {
		/* The request is not dropping: stop taking it and poll. */
		disable_irq_nosync(KY_IRQ);
		mod_timer(&dk->poll,
			  jiffies + max(1UL, msecs_to_jiffies(POLL_MS)));
		pr_warn("dp10-keys: interrupt storm, falling back to %d ms polling\n",
			POLL_MS);
	}
	return IRQ_HANDLED;
}

static void dp10_keys_poll(struct timer_list *t)
{
	struct dp10_keys *dk = timer_container_of(dk, t, poll);
	unsigned long flags;
	unsigned int ms;

	dp10_keys_service(dk);
	/* Read irq_ok after servicing, under the lock, so a storm give-up
	 * that raced this poll is not overwritten with the slow interval
	 * for more than the one already-pending period. */
	spin_lock_irqsave(&dk->lock, flags);
	ms = dk->irq_ok ? FALLBACK_POLL_MS : POLL_MS;
	spin_unlock_irqrestore(&dk->lock, flags);
	mod_timer(&dk->poll, jiffies + max(1UL, msecs_to_jiffies(ms)));
}
#else
static void dp10_keys_poll(struct timer_list *t)
{
	struct dp10_keys *dk = timer_container_of(dk, t, poll);
	u16 now[KY_WORDS];
	unsigned int k;

	for (k = 0; k < KY_WORDS; k++)
		now[k] = __raw_readw(KY_REG(2 * k));
	/* the scanner may wait for the flag to be cleared before it delivers the next result */
	__raw_writew(KY_FLAG_ACK, KY_REG(KY_FLAG));
	dp10_keys_scan(dk, now);
	mod_timer(&dk->poll, jiffies + max(1UL, msecs_to_jiffies(POLL_MS)));
}
#endif

static void dp10_keys_hw_init(void)
{
	__raw_writew(KY_CTRL_RESET, KY_REG(KY_CTRL));
	udelay(100);
	__raw_writew(KY_CTRL_ENABLE, KY_REG(KY_CTRL));
	__raw_writew(KY_FLAG_CLEAR_LOW, KY_REG(KY_FLAG));
	__raw_writew(KY_FLAG_ACK, KY_REG(KY_FLAG));
	/* Registers 0x0e, 0x16 and 0x18 are left unwritten: polling reads work without them. */
	/* They may matter for the interrupt path (dp10-keymap.md 4); unconfirmed on hardware. */
	__raw_writew(0x0fff, KY_REG(0x1a));
	__raw_writew(0x00ff, KY_REG(0x1c));
	/*
	 * Bit 9 of 0x10 is needed even though polling does not use interrupts: without this write the
	 * key words stayed empty on the XD-Y6500. Reading bit 9 as the interrupt-mode bit is a guess.
	 */
	__raw_writew(0x0200, KY_REG(0x10));
}

static int dp10_keys_probe(struct platform_device *pdev)
{
	struct dp10_keys *dk;
	struct input_dev *input;
	unsigned int i, k;
	int ret;

	dk = devm_kzalloc(&pdev->dev, sizeof(*dk), GFP_KERNEL);
	if (!dk)
		return -ENOMEM;
	input = devm_input_allocate_device(&pdev->dev);
	if (!input)
		return -ENOMEM;
	dk->input = input;
	timer_setup(&dk->poll, dp10_keys_poll, 0);
#ifdef CONFIG_DP10_KEY_IRQ
	spin_lock_init(&dk->lock);
#endif
	memcpy(dk->keymap, dp10_keymap, sizeof(dk->keymap));

	input->name = "DP10 keys";
	input->phys = "dp10-keys/input0";
	input->id.bustype = BUS_HOST;
	input->keycode = dk->keymap;
	input->keycodesize = sizeof(dk->keymap[0]);
	input->keycodemax = KY_IDS;
	input_set_capability(input, EV_MSC, MSC_SCAN);
	__set_bit(EV_KEY, input->evbit);
	__set_bit(EV_REP, input->evbit);
	for (i = 0; i < KY_IDS; i++)
		if (dk->keymap[i])
			__set_bit(dk->keymap[i], input->keybit);
	for (i = 0; i < ARRAY_SIZE(symbol_layer); i++)
		__set_bit(symbol_layer[i].alt, input->keybit);
	__clear_bit(KEY_RESERVED, input->keybit);

	/* take the current state as the baseline: keys held now are not reported as presses */
	dp10_keys_hw_init();
	for (k = 0; k < KY_WORDS; k++)
		dk->prev_words[k] = __raw_readw(KY_REG(2 * k));
#ifdef CONFIG_DP10_KEY_IRQ
	/* Drop any flag left over from before the baseline, so enabling the
	 * interrupt does not immediately fire for a pre-baseline state. */
	__raw_writew(KY_FLAG_ACK | KY_FLAG_CLEAR_LOW, KY_REG(KY_FLAG));
#else
	__raw_writew(KY_FLAG_ACK, KY_REG(KY_FLAG));
#endif

	ret = input_register_device(input);
	if (ret)
		return ret;
#ifdef CONFIG_DP10_KEY_IRQ
	/* Register first, request second: the handler reports input events,
	 * so the input device must already be live when it can run. */
	ret = request_irq(KY_IRQ, dp10_keys_irq, 0, "dp10-keys", dk);
	if (ret) {
		dev_warn(&pdev->dev,
			 "key interrupt request failed (%d), polling every %d ms\n",
			 ret, POLL_MS);
	} else {
		dk->irq_ok = true;
	}
	mod_timer(&dk->poll, jiffies + max(1UL, msecs_to_jiffies(
		dk->irq_ok ? FALLBACK_POLL_MS : POLL_MS)));
	if (dk->irq_ok)
		dev_info(&pdev->dev,
			 "key scanner ready (experimental irq %d, fallback polling every %d ms)\n",
			 KY_IRQ, FALLBACK_POLL_MS);
#else
	mod_timer(&dk->poll, jiffies + max(1UL, msecs_to_jiffies(POLL_MS)));
	dev_info(&pdev->dev, "key scanner ready (polling every %d ms)\n", POLL_MS);
#endif
	return 0;
}

static struct platform_driver dp10_keys_driver = {
	.probe	= dp10_keys_probe,
	.driver	= {
		.name	= "dp10-keys",
	},
};

static int __init dp10_keys_init(void)
{
	struct platform_device *pdev;
	int ret;

	ret = platform_driver_register(&dp10_keys_driver);
	if (ret)
		return ret;
	pdev = platform_device_register_simple("dp10-keys", -1, NULL, 0);
	if (IS_ERR(pdev)) {
		platform_driver_unregister(&dp10_keys_driver);
		return PTR_ERR(pdev);
	}
	return 0;
}
device_initcall(dp10_keys_init);
