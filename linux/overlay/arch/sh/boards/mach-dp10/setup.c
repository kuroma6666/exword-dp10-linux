// SPDX-License-Identifier: GPL-2.0-only
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/memblock.h>
#ifdef CONFIG_SH_DP10_USB_ETH
#include <linux/platform_device.h>
#include <linux/sh_intc.h>
#include <linux/usb/r8a66597.h>
#endif
#include <asm/machvec.h>
#include "dp10.h"

#ifdef CONFIG_SH_DP10_USB_ETH
/*
 * Experimental, opt-in only (CONFIG_SH_DP10_USB_ETH, default off): with
 * the option off this device is not registered and no USB register is
 * touched. Not confirmed on the real device.
 *
 * USB function controller at 0xa4d80000 (P2), INTEVT 0xa20. This is the
 * SH7724 USB0 assignment (arch/sh/boards/mach-kfr2r09 registers the same
 * block as an r8a66597_udc gadget), which the DP10 peripheral layout
 * otherwise follows; on the SH7724 that channel is also wired as host
 * and the gadget channel is USB1 at 0xa4d90000/0xa40, so which channel
 * the DP10 micro-USB connector reaches, and whether the firmware leaves
 * the USB clock running, is not confirmed on the real device yet
 * (docs/linux/linux-hw-notes.md). The register file is the R8A66597 /
 * USBHS one, so the existing r8a66597_udc driver is used as-is, with
 * g_ether (CDC ECM) on top. PIO only: no DMA channel assignment is
 * known, so sudmac stays off.
 */
static struct r8a66597_platdata dp10_usb_data = {
	.on_chip	= 1,
	.endian		= 1,	/* big-endian FIFO ports */
};

static struct resource dp10_usb_resources[] = {
	{
		.name	= "USB",
		.start	= 0x04d80000,
		.end	= 0x04d800ff,
		.flags	= IORESOURCE_MEM,
	}, {
		.start	= evt2irq(0xa20),
		.end	= evt2irq(0xa20),
		.flags	= IORESOURCE_IRQ,
	},
};

static struct platform_device dp10_usb_device = {
	.name		= "r8a66597_udc",
	.id		= 0,
	.num_resources	= ARRAY_SIZE(dp10_usb_resources),
	.resource	= dp10_usb_resources,
	.dev		= {
		.platform_data = &dp10_usb_data,
	},
};

static int __init dp10_usb_init(void)
{
	return platform_device_register(&dp10_usb_device);
}
device_initcall(dp10_usb_init);
#endif /* CONFIG_SH_DP10_USB_ETH */

static void __init dp10_setup(char **cmdline_p)
{
	dp10_early_console_init();
	pr_info("CASIO EX-word DP10 board support (boot protocol v1)\n");
}

static void __init dp10_mem_reserve(void)
{
	memblock_reserve(DP10_VRAM_PHYS, DP10_VRAM_RESERVE);
}

static int __init dp10_clk_init(void)
{
	dp10_timer_init();
	return 0;
}

static struct sh_machine_vector mv_dp10 __initmv = {
	.mv_name	= "CASIO DP10",
	.mv_setup	= dp10_setup,
	.mv_mem_reserve	= dp10_mem_reserve,
	.mv_clk_init	= dp10_clk_init,
};
