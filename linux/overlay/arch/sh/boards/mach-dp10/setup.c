// SPDX-License-Identifier: GPL-2.0-only
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/memblock.h>
#include <asm/machvec.h>
#include "dp10.h"

#ifdef CONFIG_SH_DP10_SDHI
#include <linux/mmc/host.h>
#include <linux/platform_data/tmio.h>
#include <linux/platform_device.h>
#include <linux/sh_intc.h>

/*
 * Experimental microSD slot on the SDHI block at 0xa4cf0000 (P2),
 * INTEVT 0x4e0/0x500/0x520. This is the SH7724 SDHI1 assignment. That
 * the DP10 uses the same one is an assumption: its interrupt controller
 * has the SH7724 layout, but some sources differ. The wiring, interrupt
 * routing, input clock, card power and pin configuration have not been
 * confirmed on the real device, and the firmware setup is assumed to
 * be usable as-is. The MMCIF block at
 * 0xa4ca0000 is the likely eMMC side and is not described here.
 *
 * PIO only: no DMA channel assignment is known, so chan_priv_* stay
 * NULL, which makes renesas_sdhi_sys_dmac_request_dma() return
 * without requesting a channel. CONFIG_MMC_SDHI_SYS_DMAC still has
 * to stay enabled, as that file registers the "sh_mobile_sdhi"
 * platform driver.
 *
 * Card detection is polled. Card presence and write protection are
 * read from the controller's status register, so if those signals are
 * not wired, a card may go undetected or appear read-only. Mount
 * read-only until the real wiring is known. The tmio core always
 * allows a 4-bit bus, so DAT1-3 are used when the card supports it.
 * SD high-speed timing is not advertised and SDIO is disabled. MMC is
 * disabled too, so that an internal eMMC is not attached as a writable
 * disk if the assumed block turns out to be wired to it.
 *
 * This whole block is compiled out unless CONFIG_SH_DP10_SDHI is
 * explicitly enabled; the default kernel never registers the device
 * and never touches these registers.
 */
static struct tmio_mmc_data dp10_sdhi_data = {
	.capabilities	= MMC_CAP_NEEDS_POLL,
	.capabilities2	= MMC_CAP2_NO_SDIO | MMC_CAP2_NO_MMC,
	.ocr_mask	= MMC_VDD_32_33 | MMC_VDD_33_34,
};

static struct resource dp10_sdhi_resources[] = {
	{
		.name	= "SDHI",
		.start	= 0x04cf0000,
		.end	= 0x04cf00ff,
		.flags	= IORESOURCE_MEM,
	}, {
		.start	= evt2irq(0x4e0),
		.flags	= IORESOURCE_IRQ,
	},
};

static struct platform_device dp10_sdhi_device = {
	.name		= "sh_mobile_sdhi",
	.id		= 0,
	.num_resources	= ARRAY_SIZE(dp10_sdhi_resources),
	.resource	= dp10_sdhi_resources,
	.dev		= {
		.platform_data = &dp10_sdhi_data,
	},
};

static int __init dp10_sdhi_init(void)
{
	pr_warn("DP10 SDHI: experimental, not verified on real hardware\n");
	return platform_device_register(&dp10_sdhi_device);
}
device_initcall(dp10_sdhi_init);
#endif /* CONFIG_SH_DP10_SDHI */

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
