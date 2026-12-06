/* SPDX-License-Identifier: MIT */
#ifndef ARCH_H
#define ARCH_H

#include <dp10/boot.h>

extern u32 arch_get_sr(void);
extern u32 arch_get_vbr(void);
extern u32 arch_get_gbr(void);
extern void arch_mask_irq(void);
extern void cache_writeback_invalidate_lines(u32 addr, u32 nlines);

#endif
