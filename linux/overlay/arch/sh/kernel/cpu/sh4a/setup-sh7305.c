// SPDX-License-Identifier: GPL-2.0-only
/*
 * SH7305 setup: TMU0 and the interrupt controller (only the TMU0 sources).
 *
 * Values and layout follow linux-casio (arch/sh/kernel/cpu/sh4a/setup-sh7305.c,
 * commit 2b8686287) and equal the SH7724 entries of mainline setup-sh7724.c
 * (IMR4/IMCR4 0xa4080090/0xa40800d0, IPRA 0xa4080000, INTEVT 0x400/0x420/0x440).
 * The TMU0 base differs from SH7724 (0xa4490000, not 0xffd80000).
 * Sources other than TMU0 are not described: their assignment on the
 * DATAPLUS 5 is not known.
 */
#include <linux/init.h>
#include <linux/io.h>
#include <linux/ioport.h>
#include <linux/platform_device.h>
#include <linux/sh_timer.h>
#include <linux/sh_intc.h>
#include <asm/irq.h>
#include <asm/platform_early.h>

static struct sh_timer_config tmu0_platform_data = {
	.channels_mask = 7,
};

static struct resource tmu0_resources[] = {
	DEFINE_RES_MEM(0xa4490000, 0x2c),
	DEFINE_RES_IRQ(evt2irq(0x400)),
	DEFINE_RES_IRQ(evt2irq(0x420)),
	DEFINE_RES_IRQ(evt2irq(0x440)),
};

static struct platform_device tmu0_device = {
	.name		= "sh-tmu",
	.id		= 0,
	.dev = {
		.platform_data	= &tmu0_platform_data,
	},
	.resource	= tmu0_resources,
	.num_resources	= ARRAY_SIZE(tmu0_resources),
};

static struct platform_device *sh7305_early_devices[] __initdata = {
	&tmu0_device,
};

static struct platform_device *sh7305_devices[] __initdata = {
	&tmu0_device,
};

static int __init sh7305_devices_setup(void)
{
	return platform_add_devices(sh7305_devices, ARRAY_SIZE(sh7305_devices));
}
arch_initcall(sh7305_devices_setup);

void __init plat_early_device_setup(void)
{
	/*
	 * No CPG write: MSTPCR0 bit15 (TMU0 clock stop) reads 0 on the DATAPLUS 5 (read by a test add-in),
	 * so the TMU0 clock is already supplied. linux-casio clears the bit here; not needed.
	 */
	sh_early_platform_add_devices(sh7305_early_devices,
				      ARRAY_SIZE(sh7305_early_devices));
}

enum {
	UNUSED = 0,
	TMU0_TUNI0, TMU0_TUNI1, TMU0_TUNI2,
};

static struct intc_vect vectors[] __initdata = {
	INTC_VECT(TMU0_TUNI0, 0x400),
	INTC_VECT(TMU0_TUNI1, 0x420),
	INTC_VECT(TMU0_TUNI2, 0x440),
};

static struct intc_mask_reg mask_registers[] __initdata = {
	{ 0xa4080090, 0xa40800d0, 8, /* IMR4 / IMCR4 */
	  { 0, TMU0_TUNI2, TMU0_TUNI1, TMU0_TUNI0, 0, 0, 0, 0 } },
};

static struct intc_prio_reg prio_registers[] __initdata = {
	{ 0xa4080000, 0, 16, 4, /* IPRA */
	  { TMU0_TUNI0, TMU0_TUNI1, TMU0_TUNI2, 0 } },
};

static struct intc_desc intc_desc __initdata = {
	.name = "sh7305",
	.hw = INTC_HW_DESC(vectors, NULL, mask_registers, prio_registers,
			   NULL, NULL),
};

void __init plat_irq_setup(void)
{
	register_intc_controller(&intc_desc);
}
