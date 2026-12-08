#!/bin/bash
# SPDX-License-Identifier: MIT
# dp5ld のホスト試験(WSL の gcc)。警告を多めに有効にし、警告 0 を要求する。ASan・UBSan 付き。
# DP10 の照合(loader/stage1/dp10_gate.c)も一緒にビルドして、DP10 の値を DP5 の照合が断ることを確かめる。
# dp10_gate.c の読み(32 bit の番地を直接ポインタにする)は 64 bit のホストでは警告になる。ホストでは呼ばないので、この 1 種類だけ警告を外す。
set -euo pipefail
HERE=$(cd "$(dirname "$0")/.." && pwd)
TOP=$(cd "$HERE/.." && pwd)
OUT=${TMPDIR:-/tmp}/dp5ld_test
gcc -std=gnu17 -Wall -Wextra -Wpedantic -Werror -O1 -fsanitize=address,undefined -fno-sanitize-recover=undefined -Wno-int-to-pointer-cast     -I"$TOP/include" -o "$OUT" "$HERE/tests/test_dp5ld.c" "$TOP/loader/stage1/dp10_gate.c" "$TOP/loader/stage1/font5x7.c"
"$OUT"
