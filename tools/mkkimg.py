#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""vmlinux.bin に DP10 ローダ用の kimg ヘッダ(256 バイト)を付ける。欄は include/dp10/boot.h の struct kimg_header と同じ。"""
import struct
import sys

KIMG_MAGIC = b"DP1KIMG1"
KIMG_VERSION = 1
KIMG_HEADER_BYTES = 0x100
CMDLINE_MAX_CHARS = 220  # include/dp10/boot.h の KIMG_CMDLINE_MAX_CHARS と同じ。221 文字目以降は、ローダが黙って切る
HEADER_FIELDS = ">IIIIII"  # version, size, dst, entry, zero_page, body_sum
# ローダの kimg_header_ok(loader/stage1/kimg_load.h)と同じ条件。定数は include/dp10/addrs.h と同じ
RAM_PHYS = 0x0C000000
VRAM_PHYS = 0x0CA00000
KERNEL_FLUSH_AREA_END_PHYS = RAM_PHYS + 0x00800000
ZERO_PAGE_BYTES = 0x1000


def check(dst, entry, zp, size):
    """ローダが拒むヘッダを作らない。合わなければ理由を出して止める"""
    entry_phys = entry & 0x1FFFFFFF
    if not (0 <= dst <= 0xFFFFFFFF and 0 <= entry <= 0xFFFFFFFF and 0 <= zp <= 0xFFFFFFFF):
        sys.exit("dst/entry/zero_page が 32 bit に収まらない")
    if dst % 4:
        sys.exit("dst が 4 の倍数でない: 0x%08X" % dst)
    if entry % 2:
        sys.exit("entry が偶数でない: 0x%08X" % entry)
    if dst < RAM_PHYS or dst + size > VRAM_PHYS:
        sys.exit("本体が RAM 先頭から VRAM の手前に収まらない: dst=0x%08X size=%d" % (dst, size))
    if dst + size > KERNEL_FLUSH_AREA_END_PHYS:
        sys.exit("本体がキャッシュを追い出す範囲(8 MiB)の終わりを超える: dst=0x%08X size=%d" % (dst, size))
    if entry & 0xE0000000 != 0x80000000 or not (dst <= entry_phys < dst + size):
        sys.exit("entry が P1 で本体の範囲に入らない: 0x%08X" % entry)
    if zp:
        if zp % ZERO_PAGE_BYTES:
            sys.exit("zero_page が 4 KiB 境界でない: 0x%08X" % zp)
        if not (dst <= zp and zp + ZERO_PAGE_BYTES <= dst + size):
            sys.exit("zero_page の 4 KiB が本体に収まらない: 0x%08X" % zp)
        if zp <= entry_phys < zp + ZERO_PAGE_BYTES:
            sys.exit("entry が zero_page の中にある(kboot が消す): entry=0x%08X zero_page=0x%08X" % (entry, zp))


def main():
    if len(sys.argv) != 7:
        sys.exit("usage: mkkimg.py vmlinux.bin dst_phys entry_p1 zero_page_phys cmdline out.kimg")
    binf, dst, entry, zp, cmd, out = sys.argv[1:]
    body = open(binf, "rb").read()
    if not body:
        sys.exit("本体が空")
    # 本体を 4 の倍数まで 0 で埋める(ローダの検査が 4 の倍数の大きさを要る。和は埋めた後で計算する)
    body += b"\0" * (-len(body) % 4)
    check(int(dst, 0), int(entry, 0), int(zp, 0), len(body))
    cmdb = cmd.encode("ascii")
    if len(cmdb) > CMDLINE_MAX_CHARS:
        sys.exit("cmdline too long: %d > %d" % (len(cmdb), CMDLINE_MAX_CHARS))
    # 本体を 4 バイトずつ、ビッグエンディアンの 32 bit 語として足す(ローダの計算と同じ。本体は 4 の倍数に埋めてある)
    bsum = sum(struct.unpack(">%dI" % (len(body) // 4), body)) & 0xFFFFFFFF
    if bsum == 0:
        print("warning: 本体の和が 0 なので、ローダは「和なし」と区別できず照合しない", file=sys.stderr)
    hdr = KIMG_MAGIC + struct.pack(HEADER_FIELDS, KIMG_VERSION, len(body), int(dst, 0), int(entry, 0), int(zp, 0), bsum)
    hdr += cmdb + b"\0" * (KIMG_HEADER_BYTES - len(hdr) - len(cmdb))
    open(out, "wb").write(hdr + body)
    print(f"kimg: {len(body)} bytes, dst=0x{int(dst, 0):08X} entry=0x{int(entry, 0):08X} zero_page=0x{int(zp, 0):08X} body_sum=0x{bsum:08X}")


main()
