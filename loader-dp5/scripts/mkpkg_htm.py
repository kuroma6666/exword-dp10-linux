# SPDX-License-Identifier: MIT
"""DP5LP のパッケージの htm 3 本を CRLF で書き出す。LF のままだと OS がアドインを起動しない。
使い方:
  mkpkg_htm.py write DIR   DIR に diction.htm・infodp5.htm・infogt5.htm を CRLF で書く
  mkpkg_htm.py check DIR   DIR の *.htm に、CR の付かない LF が無いことを確かめる
"""
import sys
from pathlib import Path

FILES = {
    "diction.htm": ['<html>', '<head>', '<title>DP5LP</title>', '<meta name="soft" content="OFF">',
                    '</head>', '<body>', '</body>', '</html>'],
    "infodp5.htm": ['dicapl="700"', 'id="DP5LP"', 'history="OFF"', 'kjump="OFF"', '', '#switch;'],
    "infogt5.htm": ['more_srch="OFF"', 'narrow_srch="OFF"', 'order_srch="OFF"', 'center="OFF"',
                    'tts_lang="of"', 'addin="ON,dp5ld.d01"', 'jp_lang="of"', 'pic_prev="OFF"',
                    'list_idec="OFF"'],
}


def bare_lf(data: bytes) -> int:
    return data.replace(b"\r\n", b"").count(b"\n")


def main(argv):
    if len(argv) != 3 or argv[1] not in ("write", "check"):
        print(__doc__, file=sys.stderr)
        return 2
    d = Path(argv[2])
    if argv[1] == "write":
        d.mkdir(parents=True, exist_ok=True)
        for name, lines in FILES.items():
            (d / name).write_bytes("".join(s + "\r\n" for s in lines).encode("ascii"))
        return 0
    bad = 0
    files = sorted(d.glob("*.htm"))
    if not files:
        print("htm が無い: %s" % d, file=sys.stderr)
        return 1
    for f in files:
        n = bare_lf(f.read_bytes())
        if n:
            print("LF のみの行がある: %s (%d 行)" % (f, n), file=sys.stderr)
            bad += 1
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
