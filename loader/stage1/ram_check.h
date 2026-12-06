/* SPDX-License-Identifier: MIT */
#ifndef RAM_CHECK_H
#define RAM_CHECK_H

#include <dp10/boot.h>

#define RAM_CHECK_POINTS 25

/* 失敗のとき、最初の不良番地(物理) */
extern u32 ram_bad_addr;

#ifdef LOADER_GATE
/* 0 = 正常。RAM の検査の値を R4 に残さない */
int ram_check_restoring(void);
#else
int ram_test_full_pattern(void);
#endif

#endif
