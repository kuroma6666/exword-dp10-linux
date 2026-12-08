#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""loader/stage1/font5x7.c の字形の表から、U-Boot のボードコードが読む font5x7.h を作る。表そのものは写さず、ビルドのたびに作る。
usage: gen_font_header.py loader/stage1/font5x7.c out/font5x7.h"""
import re
import sys

if len(sys.argv) != 3:
    sys.exit(__doc__)
rows = re.findall(r"\{(0x[0-9A-Fa-f]{2}(?:,0x[0-9A-Fa-f]{2}){4})\}", open(sys.argv[1], encoding="utf-8").read())
if len(rows) != 95:
    sys.exit("font5x7.c の字形が 95 字でない: %d" % len(rows))
body = ",\n".join("    {%s}" % r for r in rows)
open(sys.argv[2], "w", encoding="utf-8").write(
    "/* 自動生成: uboot/gen_font_header.py が loader/stage1/font5x7.c から作る。直接は直さない。列 5 本、各列の bit0 が上端。ASCII 0x20-0x7E。 */\n"
    "#ifndef FONT5X7_H\n#define FONT5X7_H\n#include <linux/types.h>\n"
    "static const u8 font5x7[95][5] = {\n%s\n};\n#endif\n" % body)
