// SPDX-License-Identifier: GPL-2.0-only
/*
 * CASIO EX-word DP10 clocks. The CPG is never written: the clock tree is left as the
 * firmware set it. Only a fixed "cpu_clk" is registered, because arch/sh derives
 * loops_per_jiffy (udelay/mdelay) from it. The experimental CONFIG_SH_DP10_SDHI (default
 * off) adds a placeholder SDHI clock.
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

#ifdef CONFIG_SH_DP10_SDHI
/*
 * SDHI input clock. The peripheral clock is not decoded either (the CPG is
 * left as the firmware set it), so this is a placeholder rate that only
 * bounds the card clock the driver asks for; the divider register it
 * programs is what would matter on the real device. The real input
 * frequency is unconfirmed, so the actual card clock may differ from
 * what the driver intends.
 */
#define DP10_SDHI_CLK_HZ_PLACEHOLDER	50000000UL

static struct clk dp10_sdhi_clk = {
	.rate = DP10_SDHI_CLK_HZ_PLACEHOLDER,
};
#endif

static struct clk_lookup lookups[] = {
	CLKDEV_CON_ID("cpu_clk", &dp10_cpu_clk),
#ifdef CONFIG_SH_DP10_SDHI
	CLKDEV_DEV_ID("sh_mobile_sdhi.0", &dp10_sdhi_clk),
#endif
};

int __init arch_clk_init(void)
{
	int ret = clk_register(&dp10_cpu_clk);

	if (ret)
		return ret;
#ifdef CONFIG_SH_DP10_SDHI
	ret = clk_register(&dp10_sdhi_clk);
	if (ret)
		return ret;
#endif
	clkdev_add_table(lookups, ARRAY_SIZE(lookups));
	return 0;
}
