/* SPDX-License-Identifier: MIT */
#ifndef OS_SERVICE_H
#define OS_SERVICE_H

#include <dp10/boot.h>

extern int os_refresh_rect(int x, int y, int w, int h);
extern int os_service_call(int a, int b, int c, int n);

static inline void os_refresh_full_screen(void) { os_refresh_rect(-48, 0, SCREEN_W, SCREEN_H); }

#endif
