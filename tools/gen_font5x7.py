#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""画面表示用の 5x7 フォントの表を、字形の絵から作る。
入力: loader/stage1/font5x7.glyphs(1 字 = 見出し `# 0x41 'A'` と 7 行 x 5 桁の絵。# が点灯、. が消灯。`## ` で始まる行は注釈)
出力: loader/stage1/font5x7.c(列 5 本、各列の bit0 が上端)
      docs/spec/images/font5x7-map.svg(95 字のフォントマップ)、font5x7-sample.svg(ローダの画面の文字列の見本)
usage: python3 tools/gen_font5x7.py [--check]   --check は、ファイルを書かず、今の font5x7.c と SVG 2 枚が絵から作ったものと一致するかを確かめる(違えば終了コード 1)。"""
import os
import re
import sys

TOP = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(TOP, "loader", "stage1", "font5x7.glyphs")
DST = os.path.join(TOP, "loader", "stage1", "font5x7.c")
IMG = os.path.join(TOP, "docs", "spec", "images")
FIRST, LAST = 0x20, 0x7E
ROWS, COLS = 7, 5


def parse(path):
    glyphs = {}
    code = None
    rows = []
    for n, line in enumerate(open(path, encoding="utf-8").read().split("\n"), 1):
        if line.startswith("## ") or line == "##" or (not line.strip() and code is None):
            continue
        m = re.match(r"# 0x([0-9A-F]{2}) '(.+)'$", line)
        if m:
            if code is not None:
                raise SystemExit("%s:%d: 前の字 0x%02X の絵が 7 行に足りない" % (path, n, code))
            code = int(m.group(1), 16)
            rows = []
            if code in glyphs:
                raise SystemExit("%s:%d: 0x%02X が 2 回ある" % (path, n, code))
            continue
        if code is None:
            raise SystemExit("%s:%d: 見出しの前に絵がある" % (path, n))
        if not re.fullmatch(r"[#.]{%d}" % COLS, line):
            raise SystemExit("%s:%d: 絵の行は # と . の %d 文字: %r" % (path, n, COLS, line))
        rows.append(line)
        if len(rows) == ROWS:
            glyphs[code] = rows
            code = None
    if code is not None:
        raise SystemExit("%s: 最後の字 0x%02X の絵が足りない" % (path, code))
    missing = [c for c in range(FIRST, LAST + 1) if c not in glyphs]
    if missing or len(glyphs) != LAST - FIRST + 1:
        raise SystemExit("字が揃っていない(0x20〜0x7E の 95 字)。足りない: %s" % ", ".join("0x%02X" % c for c in missing))
    return glyphs


def columns(rows):
    # 桁 c の値: 行 r が点灯なら bit r を立てる(bit0 が上端)
    return [sum(1 << r for r in range(ROWS) if rows[r][c] == "#") for c in range(COLS)]


def render(glyphs):
    out = ["/* SPDX-License-Identifier: MIT */",
           "/* 自動生成: tools/gen_font5x7.py が font5x7.glyphs の絵から作る。直接は直さない。列 5 本、各列の bit0 が上端。ASCII 0x20-0x7E。 */",
           "#include <dp10/font5x7.h>",
           "",
           "const u8 font5x7[95][5] = {"]
    for c in range(FIRST, LAST + 1):
        name = "SPACE" if c == 0x20 else chr(c)
        # コメント内の */ と \ を避けるため、記号は 16 進だけにする
        label = "0x%02X" % c if not name.isalnum() else "0x%02X %s" % (c, name)
        out.append("    {%s}, /* %s */" % (",".join("0x%02X" % v for v in columns(glyphs[c])), label))
    out.append("};")
    return "\n".join(out) + "\n"


def _dots(rows, x0, y0, pitch, size):
    # 点灯した点を、1 つの path の正方形(M x y h s v s h -s z)にする
    d = []
    for r in range(ROWS):
        for c in range(COLS):
            if rows[r][c] == "#":
                d.append("M%d %dh%dv%dh-%dz" % (x0 + c * pitch, y0 + r * pitch, size, size, size))
    return "".join(d)


def _svg(w, h, body):
    head = '<svg xmlns="http://www.w3.org/2000/svg" width="%d" height="%d" viewBox="0 0 %d %d">' % (w, h, w, h)
    return head + "\n" + '<rect width="%d" height="%d" fill="#fff"/>' % (w, h) + "\n" + body + "</svg>\n"


def render_map(glyphs):
    # 16 字 x 6 行(0x20〜0x7F の並び。0x7F は空き)。各字に 16 進の文字コードの見出しを付ける
    pitch, size, cw, ch, left, top = 8, 7, 80, 96, 40, 40
    out = ['<g font-family="monospace" font-size="12" fill="#333" text-anchor="middle">']
    for col in range(16):
        out.append('<text x="%d" y="%d">+%X</text>' % (left + col * cw + cw // 2, 24, col))
    for row in range(6):
        out.append('<text x="%d" y="%d">0x%X_</text>' % (20, top + row * ch + ch // 2 + 4, 2 + row))
    out.append("</g>")
    out.append('<g stroke="#bbb" fill="none">')
    for row in range(7):
        out.append('<path d="M%d %dh%d"/>' % (left, top + row * ch, 16 * cw))
    for col in range(17):
        out.append('<path d="M%d %dv%d"/>' % (left + col * cw, top, 6 * ch))
    out.append("</g>")
    out.append('<g font-family="monospace" font-size="12" fill="#555" text-anchor="middle">')
    for c in range(FIRST, LAST + 1):
        i = c - FIRST
        out.append('<text x="%d" y="%d">%02X</text>' % (left + (i % 16) * cw + cw // 2, top + (i // 16) * ch + 16, c))
    out.append("</g>")
    out.append('<g fill="#000">')
    for c in range(FIRST, LAST + 1):
        i = c - FIRST
        x0 = left + (i % 16) * cw + (cw - (COLS * pitch - (pitch - size))) // 2
        y0 = top + (i // 16) * ch + 28
        d = _dots(glyphs[c], x0, y0, pitch, size)
        if d:
            out.append('<path d="%s"/>' % d)
    out.append("</g>")
    return _svg(left + 16 * cw + 20, top + 6 * ch + 20, "\n".join(out) + "\n")


SAMPLES = ["DP10 LOADER v1", "RAM OK", "BODY SUM 89ABCDEF", "SIZE 01234567"]


def render_sample(glyphs):
    # ローダの画面に出る文字列の見本。1 字 = 5 桁 + 字間 1 桁、1 点 = 10 px の間隔に 8 px の正方形
    pitch, size, margin = 10, 8, 20
    adv = (COLS + 1) * pitch
    line = (ROWS + 2) * pitch
    width = max(len(t) for t in SAMPLES) * adv + 2 * margin
    height = len(SAMPLES) * line + 2 * margin
    d = []
    for n, text in enumerate(SAMPLES):
        for k, ch in enumerate(text):
            d.append(_dots(glyphs[ord(ch)], margin + k * adv, margin + n * line, pitch, size))
    body = '<g fill="#000"><path d="%s"/></g>\n' % "".join(d)
    return _svg(width, height, body)


def main():
    args = sys.argv[1:]
    if args not in ([], ["--check"]):
        print("usage: python3 tools/gen_font5x7.py [--check]", file=sys.stderr)
        sys.exit(2)
    glyphs = parse(SRC)
    outputs = [(DST, render(glyphs)),
               (os.path.join(IMG, "font5x7-map.svg"), render_map(glyphs)),
               (os.path.join(IMG, "font5x7-sample.svg"), render_sample(glyphs))]
    if args == ["--check"]:
        bad = []
        for path, text in outputs:
            if not os.path.exists(path) or open(path, encoding="utf-8", newline="").read() != text:
                bad.append(path)
        if bad:
            print("字形の絵から作ったものと違う: %s。python3 tools/gen_font5x7.py で作り直す" % ", ".join(bad), file=sys.stderr)
            sys.exit(1)
        print("font5x7.c と SVG 2 枚は font5x7.glyphs と一致(95 字)")
        return
    for path, text in outputs:
        open(path, "w", encoding="utf-8", newline="\n").write(text)
        print("書いた:", path)


main()
