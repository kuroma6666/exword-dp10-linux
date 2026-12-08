// SPDX-License-Identifier: GPL-2.0-only
/*
 * SH7305 clocks, fixed. The CPG (FRQCR/PLLCR/FLLFRQ) is never read or written:
 * the DATAPLUS 5 CPG values have not been read, so the
 * linux-casio formula (clock-sh7305.c there) is not used. Two clocks are registered:
 *  - "cpu_clk": arch/sh derives loops_per_jiffy from it (placeholder, see Kconfig).
 *  - "fck" of sh-tmu.0: the TMU functional clock Pphi; the driver counts Pphi/4
 *    (estimate, see Kconfig).
 */
#include <linux/init.h>
#include <linux/clk.h>
#include <linux/clkdev.h>
#include <asm/clock.h>

static struct clk sh7305_cpu_clk = {
	.rate = CONFIG_SH7305_CPU_CLK_HZ_PLACEHOLDER,
};

static struct clk sh7305_pclk = {
	.rate = CONFIG_SH7305_PCLK_HZ_ESTIMATED,
};

static struct clk_lookup lookups[] = {
	CLKDEV_CON_ID("cpu_clk", &sh7305_cpu_clk),
	CLKDEV_ICK_ID("fck", "sh-tmu.0", &sh7305_pclk),
};

int __init arch_clk_init(void)
{
	int ret;

	ret = clk_register(&sh7305_cpu_clk);
	if (ret)
		return ret;
	ret = clk_register(&sh7305_pclk);
	if (ret)
		return ret;
	clkdev_add_table(lookups, ARRAY_SIZE(lookups));
	return 0;
}
