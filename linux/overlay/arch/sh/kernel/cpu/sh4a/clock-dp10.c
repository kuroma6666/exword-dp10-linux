// SPDX-License-Identifier: GPL-2.0-only
/*
 * CASIO EX-word DP10 clocks. The CPG is never written: the clock tree is left as the
 * firmware set it. Only a fixed "cpu_clk" is registered, because arch/sh derives
 * loops_per_jiffy (udelay/mdelay) from it.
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

#ifdef CONFIG_SH_DP10_TOUCH
/*
 * I2C (IIC0) input clock for the experimental touch support. The
 * peripheral clock is not decoded either (the CPG is left as the
 * firmware set it), so this is a placeholder rate: i2c-sh_mobile
 * derives its ICCL/ICCH timing counts from it, so if the real
 * input frequency differs, the actual bus speed differs from the
 * 100 kHz the driver intends. The value is chosen so the timing
 * counts stay in the range the driver accepts.
 *
 * The clock has no ops, so enabling it does not release the module
 * stop, as the SH7724 MSTPCR1 bit 9 clock does. The firmware is
 * assumed to have left the IIC0 module running.
 */
#define DP10_I2C_CLK_HZ_PLACEHOLDER	50000000UL

static struct clk dp10_i2c_clk = {
	.rate = DP10_I2C_CLK_HZ_PLACEHOLDER,
};
#endif

static struct clk_lookup lookups[] = {
	CLKDEV_CON_ID("cpu_clk", &dp10_cpu_clk),
#ifdef CONFIG_SH_DP10_TOUCH
	CLKDEV_DEV_ID("i2c-sh_mobile.0", &dp10_i2c_clk),
#endif
};

int __init arch_clk_init(void)
{
	int ret = clk_register(&dp10_cpu_clk);

	if (ret)
		return ret;
#ifdef CONFIG_SH_DP10_TOUCH
	ret = clk_register(&dp10_i2c_clk);
	if (ret)
		return ret;
#endif
	clkdev_add_table(lookups, ARRAY_SIZE(lookups));
	return 0;
}
