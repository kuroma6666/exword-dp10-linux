#!/bin/bash
# SPDX-License-Identifier: MIT
# 段 1: ビッグエンディアンの U-Boot(r2dplus)が QEMU の sh4eb -M r2d で動くかの確認(WSL)。DP10 のビルドとは別の木(--depth 1)を使う。
# usage: bash uboot/qemu_r2d.sh [作業ディレクトリ(既定 $O/uboot-r2d)]
# 前提: qemu-system-sh4eb(apt の qemu-system-misc)、Buildroot の sh4aeb ツールチェーン($LX/out-br)。環境変数 UBOOT_SRC は build.sh と同じ。
# 結果: $W/serial1.txt に U-Boot のログ(r2d の 2 本目のシリアル)。"=>" まで出れば成功。
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
TOP=$(cd "$HERE/.." && pwd)
O=${O:-$TOP/build}
LX=${LX:-$O/linux}
W=${1:-$O/uboot-r2d}
# shellcheck source=/dev/null
. "$TOP/third_party/deps.lock"
export PATH=/usr/local/sbin:/usr/local/bin:/usr/sbin:/usr/bin:/sbin:/bin   # Windows 側の PATH(空白入り)を持ち込まない
export PATH=$LX/out-br/host/bin:$PATH
export CROSS_COMPILE=sh4aeb-buildroot-linux-musl-
mkdir -p "$W"
SRC=$W/u-boot
if [ ! -d "$SRC" ]; then
    if [ -n "${UBOOT_SRC:-}" ]; then
        git clone --depth 1 "file://$UBOOT_SRC" "$SRC"
    else
        git init -q "$SRC"
        git -C "$SRC" fetch -q --depth 1 "$UBOOT_URL" "$UBOOT_COMMIT"
        git -C "$SRC" checkout -q FETCH_HEAD
    fi
    git -C "$SRC" apply "$HERE/patches/0001-sh-big-endian-and-skip-relocate.patch" "$HERE/patches/0003-r2dplus-big-endian-for-qemu.patch"
fi
O_UB=$W/out
mkdir -p "$O_UB"
make -C "$SRC" O="$O_UB" r2dplus_defconfig
sed -i 's/^CONFIG_SYS_LITTLE_ENDIAN=y/# CONFIG_SYS_LITTLE_ENDIAN is not set/; /^# CONFIG_SYS_BIG_ENDIAN is not set/d' "$O_UB/.config"
echo CONFIG_SYS_BIG_ENDIAN=y >> "$O_UB/.config"
make -C "$SRC" O="$O_UB" olddefconfig
make -C "$SRC" O="$O_UB" -j"$(nproc)"
file "$O_UB/u-boot"
# QEMU の r2d は -bios と -kernel では動かず、NOR フラッシュ(-drive if=pflash、16 MiB)に u-boot.bin を置く
dd if=/dev/zero of="$W/flash.img" bs=1M count=16 2>/dev/null
dd if="$O_UB/u-boot.bin" of="$W/flash.img" conv=notrunc 2>/dev/null
rm -f "$W/serial0.txt" "$W/serial1.txt"
timeout 30 qemu-system-sh4eb -M r2d -display none -monitor none -serial file:"$W/serial0.txt" -serial file:"$W/serial1.txt" \
    -drive file="$W/flash.img",format=raw,if=pflash < /dev/null > "$W/qemu.log" 2>&1 || true
echo "== serial1 (U-Boot のコンソール)"
cat -v "$W/serial1.txt"
