/* SPDX-License-Identifier: MIT */
#ifndef MMIO_H
#define MMIO_H

#include <dp10/boot.h>

#define MMIO_WORD(a) (*(volatile u32 *)(a))

static inline void mmio_write32(u32 a, u32 v) { *(volatile u32 *)a = v; }
static inline u32 mmio_read32(u32 a) { return *(volatile u32 *)a; }

#endif
