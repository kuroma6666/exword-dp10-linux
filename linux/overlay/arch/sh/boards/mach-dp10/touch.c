// SPDX-License-Identifier: GPL-2.0-only
/*
 * CASIO EX-word DP10 touch panel registration (experimental, opt-in
 * only: CONFIG_SH_DP10_TOUCH, default n).
 *
 * This file only registers devices; the I2C bus and the touch
 * converter are driven by the upstream i2c-sh_mobile and tsc2007
 * drivers. Nothing here has been exercised on real hardware.
 *
 * The public notes (docs/linux/linux-hw-notes.md section 7) expect,
 * without having tried it on a device, that pen detection is IRQ0
 * (INTEVT 0x600) plus PG0 at 0xa405012c bit 0 (0 while the pen is
 * down), and that the coordinates are read over the I2C block in
 * the 0xa4470000 range.
 *
 * The rest follows the upstream SH7724 board mach-ecovec24
 * (arch/sh/boards/mach-ecovec24/setup.c), which registers a tsc2007
 * at I2C address 0x48 on IRQ0 (INTEVT 0x600) with level-low sense,
 * and the SH7724 IIC0 assignment
 * (arch/sh/kernel/cpu/sh4a/setup-sh7724.c): base 0x04470000
 * (0xa4470000 in P2, matching the range above) and INTEVT
 * 0xe00-0xe60. That the DP10 peripheral layout follows SH7724 here
 * is an assumption, not a measurement; the DP10 assignments are
 * known to differ from SH7724 for other sources (see
 * setup-dp10.c). The tsc2007 command set (READ_X / READ_Y in
 * drivers/input/touchscreen/tsc2007.h) is the upstream driver's.
 *
 * x_plate_ohms is a placeholder: the value is the one mach-ecovec24
 * uses, and the DP10 panel resistance is unknown. It scales the
 * computed touch resistance, which sets the reported pressure; the
 * driver also drops every sample whose resistance exceeds max_rt
 * (4095 by default), so a wrong value can suppress coordinates and
 * BTN_TOUCH altogether. The I2C input clock is likewise a
 * placeholder (see clock-dp10.c).
 *
 * Unlike mach-ecovec24, nothing here sets up the module clock gate
 * or the pin functions. It assumes the firmware left the IIC0 module
 * running and SCL, SDA, IRQ0 and PG0 on the functions used here. If
 * not, touch fails even if every address and interrupt is right.
 * PG0 is read while its pin function is unknown; SH7724 has IRQ0 on
 * PTZ0, so it gives no precedent for PG0 as the pen state.
 */
#include <linux/i2c.h>
#include <linux/init.h>
#include <linux/interrupt.h>
#include <linux/io.h>
#include <linux/kernel.h>
#include <linux/platform_data/tsc2007.h>
#include <linux/platform_device.h>
#include <linux/sh_intc.h>

#define DP10_TOUCH_PG0		((void __iomem *)0xa405012cUL)

static int dp10_touch_get_pendown_state(struct device *dev)
{
	/* Expected: 0 while the pen is down (linux-hw-notes 7). */
	return !(__raw_readb(DP10_TOUCH_PG0) & 1);
}

static struct tsc2007_platform_data dp10_tsc2007_info = {
	.model			= 2007,
	/* Placeholder, taken from mach-ecovec24; panel unknown. */
	.x_plate_ohms		= 180,
	.get_pendown_state	= dp10_touch_get_pendown_state,
};

static struct i2c_board_info dp10_touch_i2c_clients = {
	I2C_BOARD_INFO("tsc2007", 0x48),
	.platform_data	= &dp10_tsc2007_info,
	.irq		= evt2irq(0x600),	/* IRQ0 */
};

/* SH7724 IIC0 assignment; assumed to apply to the DP10. */
static struct resource dp10_iic0_resources[] = {
	{
		.name	= "IIC0",
		.start	= 0x04470000,
		.end	= 0x04470018 - 1,
		.flags	= IORESOURCE_MEM,
	}, {
		.start	= evt2irq(0xe00),
		.end	= evt2irq(0xe60),
		.flags	= IORESOURCE_IRQ,
	},
};

static struct platform_device dp10_iic0_device = {
	.name		= "i2c-sh_mobile",
	.id		= 0,	/* "i2c-sh_mobile.0" clock lookup */
	.num_resources	= ARRAY_SIZE(dp10_iic0_resources),
	.resource	= dp10_iic0_resources,
};

static int __init dp10_touch_init(void)
{
	int ret;

	pr_warn("DP10 touch: experimental, not verified on real hardware\n");

	ret = i2c_register_board_info(0, &dp10_touch_i2c_clients, 1);
	if (ret)
		return ret;

	/* Same sense as mach-ecovec24 uses for its tsc2007 on IRQ0. */
	ret = irq_set_irq_type(evt2irq(0x600), IRQ_TYPE_LEVEL_LOW);
	if (ret)
		pr_warn("DP10 touch: irq_set_irq_type(IRQ0) failed (%d)\n",
			ret);

	return platform_device_register(&dp10_iic0_device);
}
device_initcall(dp10_touch_init);
