// SPDX-License-Identifier: GPL-2.0-only
/*
 * CASIO EX-word DP10 clocks. The CPG is never written: the clock tree is left as the
 * firmware set it. Only a fixed "cpu_clk" is registered, because arch/sh derives
 * loops_per_jiffy (udelay/mdelay) from it. The experimental CONFIG_SH_DP10_USB_ETH (default
 * off) adds a placeholder "usb0" clock.
 *
 * The CPU frequency is not decoded yet, so 100 MHz is only a placeholder. The SoC family goes
 * up to 533 MHz (docs/spec/soc-identification.md). If this machine runs faster than 100 MHz,
 * loops_per_jiffy is too small and udelay() returns early, so a delay is not guaranteed to
 * be long enough.
 */
#include <linux/init.h>
#include <linux/clk.h>
#include <linux/clkdev.h>
#include <asm/clock.h>

#define DP10_CPU_CLK_HZ_PLACEHOLDER	100000000UL

static struct clk dp10_cpu_clk = {
	.rate = DP10_CPU_CLK_HZ_PLACEHOLDER,
};

#ifdef CONFIG_SH_DP10_USB_ETH
/*
 * USB function clock, only for the experimental opt-in USB gadget
 * (CONFIG_SH_DP10_USB_ETH). r8a66597_udc looks up "usb0" for an on-chip
 * controller and refuses to probe without it. The rate is a placeholder
 * like the CPU one: the CPG is left as the firmware set it, so whether
 * the USB clock is actually running on the real device is unconfirmed.
 * Registering this clock writes no hardware register.
 */
#define DP10_USB_CLK_HZ_PLACEHOLDER	48000000UL

static struct clk dp10_usb_clk = {
	.rate = DP10_USB_CLK_HZ_PLACEHOLDER,
};
#endif

static struct clk_lookup lookups[] = {
	CLKDEV_CON_ID("cpu_clk", &dp10_cpu_clk),
#ifdef CONFIG_SH_DP10_USB_ETH
	CLKDEV_CON_ID("usb0", &dp10_usb_clk),
#endif
};

int __init arch_clk_init(void)
{
	int ret = clk_register(&dp10_cpu_clk);

	if (ret)
		return ret;
#ifdef CONFIG_SH_DP10_USB_ETH
	ret = clk_register(&dp10_usb_clk);
	if (ret)
		return ret;
#endif
	clkdev_add_table(lookups, ARRAY_SIZE(lookups));
	return 0;
}
