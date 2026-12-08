#!/bin/bash
# SPDX-License-Identifier: MIT
# DP10 用 U-Boot のビルドと、U-Boot + uImage の kimg の作成(WSL)。取得物・生成物は $W に置き、リポジトリには入れない。
# 最上位の `make uboot`、`make kimg-uboot` から呼ぶ(make と同じ変数 O、LX を使う)。
# usage: bash uboot/build.sh [uboot|kimg|all]   (既定 all)
#   uboot: upstream の U-Boot を、commit を固定して浅く取得し、patches/0001・0002 を当てて u-boot.bin を作る
#   kimg : uImage(linux/build.sh kernel の vmlinux.bin)と u-boot.bin を 1 つの本体にし、ローダ用ヘッダを付けて $W/img/ub-dp10.kimg を作る
# 前提: Buildroot の sh4aeb ツールチェーン($LX/out-br。make toolchain)。kimg には、さらにカーネルのビルド($LX/out。make kernel)が要る。
# patches/0003 は QEMU の r2d で確かめる qemu_r2d.sh だけが使う。DP10 のビルドには使わない。
# 版・取得元は third_party/deps.lock(一覧は third_party/DEPENDENCIES.md)から読む。
# 環境変数:
#   UBOOT_SRC     取得済みの upstream の木(git)。あれば、その HEAD の commit だけを浅く clone して使う。作業の変更は持ち込まない
#   EXTRA_CONFIG  .config への sed の式。試験用の変種を作るときに使う
#   KCMDLINE      kimg のコマンドライン。U-Boot が bootargs の元にする
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
TOP=$(cd "$HERE/.." && pwd)
O=${O:-$TOP/build}
LX=${LX:-$O/linux}
W=${W:-$O/uboot}
# shellcheck source=/dev/null
. "$TOP/third_party/deps.lock"
BR_OUT=$LX/out-br
OUT=${OUT:-$LX/out}
SRC=$W/u-boot
UB_OUT=$W/out-dp10
TEXT_PHYS=0x0C400000   # U-Boot を置く物理アドレス。defconfig の CONFIG_TEXT_BASE 0x8C400000 と合わせる
export PATH=/usr/local/sbin:/usr/local/bin:/usr/sbin:/usr/bin:/sbin:/bin   # Windows 側の PATH(空白入り)を持ち込まない
export PATH=$BR_OUT/host/bin:$PATH
export CROSS_COMPILE=sh4aeb-buildroot-linux-musl-
what=${1:-all}

do_uboot() {
    [ -x "$BR_OUT/host/bin/${CROSS_COMPILE}gcc" ] || { echo "toolchain が無い: $BR_OUT(先に make toolchain。または LX に作成済みの場所を指定)" >&2; exit 1; }
    mkdir -p "$W"
    if [ ! -d "$SRC" ]; then
        if [ -n "${UBOOT_SRC:-}" ]; then
            git clone --depth 1 "file://$UBOOT_SRC" "$SRC"
        else
            git init -q "$SRC"
            git -C "$SRC" fetch -q --depth 1 "$UBOOT_URL" "$UBOOT_COMMIT"
            git -C "$SRC" checkout -q FETCH_HEAD
        fi
        git -C "$SRC" apply --check "$HERE/patches/0001-sh-big-endian-and-skip-relocate.patch" "$HERE/patches/0002-board-dp10.patch"
        git -C "$SRC" apply "$HERE/patches/0001-sh-big-endian-and-skip-relocate.patch" "$HERE/patches/0002-board-dp10.patch"
    fi
    # 画面の字形は、ローダと同じ自作の表を使う。別の表を U-Boot 側に持たない
    python3 "$HERE/gen_font_header.py" "$TOP/loader/stage1/font5x7.c" "$SRC/board/casio/dp10/font5x7.h"
    mkdir -p "$UB_OUT"
    make -C "$SRC" O="$UB_OUT" dp10_defconfig
    if [ -n "${EXTRA_CONFIG:-}" ]; then
        sed -i "$EXTRA_CONFIG" "$UB_OUT/.config"
        make -C "$SRC" O="$UB_OUT" olddefconfig
    fi
    make -C "$SRC" O="$UB_OUT" -j"$(nproc)"
    ls -l "$UB_OUT/u-boot.bin"
}

do_kimg() {
    [ -f "$OUT/vmlinux.bin" ] || { echo "vmlinux.bin が無い: $OUT(先に make kernel)" >&2; exit 1; }
    [ -f "$UB_OUT/u-boot.bin" ] || { echo "u-boot.bin が無い: $UB_OUT(先に bash uboot/build.sh uboot)" >&2; exit 1; }
    # uImage のロード番地とエントリは、linux/build.sh の kimg と同じ値(_text、_stext)を使う
    local nm=${BR_OUT}/host/bin/sh4aeb-buildroot-linux-musl-nm
    local text entry
    text=$($nm "$OUT/kbuild/vmlinux" | awk '$3=="_text"{print "0x"$1}')
    entry=$($nm "$OUT/kbuild/vmlinux" | awk '$3=="_stext"{print "0x"$1}')
    mkdir -p "$W/img"
    "$UB_OUT/tools/mkimage" -A sh -O linux -T kernel -C none -a "$text" -e "$entry" -n "dp10 linux" -d "$OUT/vmlinux.bin" "$W/img/uImage"
    python3 "$HERE/mkubbody.py" "$UB_OUT/u-boot.bin" "$W/img/uImage" "$W/img/ub-dp10.bin"
    # dst=U-Boot の置き場、entry=その P1 アドレス、zero_page=0(U-Boot が bootm で作る)
    python3 "$TOP/tools/mkkimg.py" "$W/img/ub-dp10.bin" $TEXT_PHYS 0x8C400000 0 "${KCMDLINE:-console=tty0 rdinit=/init}" "$W/img/ub-dp10.kimg"
    ls -l "$W/img/ub-dp10.kimg"
}

case $what in
    uboot) do_uboot ;;
    kimg) do_kimg ;;
    all) do_uboot; do_kimg ;;
    *) echo "usage: $0 [uboot|kimg|all]"; exit 2 ;;
esac
