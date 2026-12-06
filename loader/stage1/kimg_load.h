/* SPDX-License-Identifier: MIT */
#ifndef KIMG_LOAD_H
#define KIMG_LOAD_H

/* 成功したら 0。失敗したら負の理由コード(ldr_reason.h)で、画面に出してから返す。
   LOADER_GATE では、R4 へ最初に書いたあとの失敗は戻らずに止まる */
int kimg_load(void);

#endif
