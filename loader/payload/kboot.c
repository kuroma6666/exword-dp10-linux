/* SPDX-License-Identifier: MIT */
/* カーネル起動用のペイロード(docs/linux/linux-boot-protocol.md 9 節)。ローダの置き場に置かれ、P1 で動く。
   カーネルの写しは P2(キャッシュなし)で行う。最終位置の P1 のキャッシュ行は、ステージ 1 が ocbp で追い出し済みなので、
   書いた内容を古い写しが潰さない。 */
#include <dp10/boot.h>

#define ZERO_PAGE_BYTES 0x1000
#define BOOT_PARAMS_COMMAND_LINE_OFFSET 0x100 /* arch/sh/include/asm/setup.h の COMMAND_LINE。root と initrd は使わない(initramfs はカーネルに内蔵) */
#define COMMAND_LINE_MAX_CHARS 255

static volatile u32 *p2_word_ptr(u32 phys) { return (volatile u32 *)P2_ADDR(phys); }
static u32 p1_addr(u32 phys) { return P1_ADDR(phys); }

static void discard_cache_range(u32 p1, u32 bytes) {
    u32 a;
    for (a = p1 & ~31u; a < p1 + bytes; a += CACHE_LINE_BYTES) {
        __asm__ volatile("ocbi @%0" : : "r"(a) : "memory");
        __asm__ volatile("icbi @%0" : : "r"(a) : "memory");
    }
}

int main(struct bootinfo *bi) {
    volatile u32 *src = p2_word_ptr(bi->kernel_src), *dst = p2_word_ptr(bi->kernel_dst);
    u32 words = (bi->kernel_size + 3) / 4, i;
    const char *cmd = (const char *)bi->cmdline;
    volatile u8 *zero_page_bytes;

    for (i = 0; i < words; i++) dst[i] = src[i];

    if (bi->zero_page) {
        volatile u32 *zero_page = p2_word_ptr(bi->zero_page);
        zero_page_bytes = (volatile u8 *)zero_page;
        for (i = 0; i < ZERO_PAGE_BYTES / 4; i++) zero_page[i] = 0;
        for (i = 0; i < COMMAND_LINE_MAX_CHARS && cmd[i]; i++) zero_page_bytes[BOOT_PARAMS_COMMAND_LINE_OFFSET + i] = (u8)cmd[i];
        zero_page_bytes[BOOT_PARAMS_COMMAND_LINE_OFFSET + i] = 0;
    }

    discard_cache_range(p1_addr(bi->kernel_dst), bi->kernel_size);
    if (bi->zero_page) discard_cache_range(p1_addr(bi->zero_page), ZERO_PAGE_BYTES);
    __asm__ volatile("synco" : : : "memory");

    {
        void (*entry)(void) = (void (*)(void))bi->kernel_entry;
        entry();
    }
    for (;;) {
    }
}
