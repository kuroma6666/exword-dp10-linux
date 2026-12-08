#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""U-Boot(u-boot.bin)と uImage を 1 つの本体にまとめる。dp10ldh はこれを kimg の本体として読み、0x0C400000 へ写して U-Boot の入口へ飛ぶ。
本体の中身: [0, OFF) = u-boot.bin + 0xFF の詰め物、[OFF, ...) = uImage。OFF は defconfig の CONFIG_BOOTCOMMAND の番地(bootm 0x8c480000)と合わせる。
kimg のヘッダ(256 バイト)は tools/mkkimg.py が付ける(uboot/build.sh がその後で呼ぶ)。
usage: mkubbody.py u-boot.bin uImage out.bin [OFF(既定 0x80000)]"""
import sys

if len(sys.argv) not in (4, 5):
    sys.exit(__doc__)
ub = open(sys.argv[1], "rb").read()
ui = open(sys.argv[2], "rb").read()
off = int(sys.argv[4], 0) if len(sys.argv) == 5 else 0x80000
# U-Boot の bss は u-boot.bin の後ろに続く(bss_end は 0x8C4216E8 前後)。uImage に重ならないよう、u-boot.bin の後ろに 64 KiB 以上の余白を要求する
if len(ub) > off - 0x10000:
    sys.exit("u-boot.bin(%d バイト)が OFF(0x%X)に近すぎる。bss が uImage に重なる" % (len(ub), off))
open(sys.argv[3], "wb").write(ub + b"\xff" * (off - len(ub)) + ui)
print("body: u-boot.bin %d + padding to 0x%X + uImage %d = %d bytes" % (len(ub), off, len(ui), off + len(ui)))
