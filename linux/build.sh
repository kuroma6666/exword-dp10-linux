#!/bin/bash
# SPDX-License-Identifier: GPL-2.0-only
# DP10 用 Linux のビルド(WSL)。取得物・ソース・生成物は $LX に置き、リポジトリには入れない。
# 最上位の `make kernel`、`make kimg` から呼ぶ(make と同じ変数 O、LX を使う)。
# usage: bash linux/build.sh [toolchain|kernel|kimg|all]   (既定 all)
#   toolchain: Buildroot で sh4aeb + musl のツールチェーンと BusyBox の rootfs(cpio)を作る(初回は 1 時間前後)
#   kernel   : Linux を展開し、overlay と patches を当て、tinyconfig + configs/dp10.fragment でビルドして vmlinux.bin を作る
#   kimg     : vmlinux.bin にローダ用ヘッダを付けて $OUT/dp10.kimg を作る
# 版・取得元・チェックサムは third_party/deps.lock(一覧は third_party/DEPENDENCIES.md)から読む。
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
TOP=$(cd "$HERE/.." && pwd)
O=${O:-$TOP/build}
LX=${LX:-$O/linux}
# shellcheck source=/dev/null
. "$TOP/third_party/deps.lock"
KVER=$LINUX_VERSION
BRVER=$BUILDROOT_VERSION
SHA256_KERNEL=$LINUX_SHA256
SHA256_BUILDROOT=$BUILDROOT_SHA256
BR_OUT=$LX/out-br
KSRC=$LX/dp10/linux
OUT=${OUT:-$LX/out}
export PATH=/usr/local/sbin:/usr/local/bin:/usr/sbin:/usr/bin:/sbin:/bin   # Windows 側の PATH(空白入り)を持ち込まない
what=${1:-all}

fetch() {
    local url=$1 file=$2 sha256=$3
    [ -f "$LX/$file" ] || (mkdir -p "$LX" && curl -sSfL -o "$LX/$file" "$url")
    echo "$sha256  $LX/$file" | sha256sum -c - || { echo "sha256 mismatch: $LX/$file (delete it and retry)" >&2; exit 1; }
}

do_toolchain() {
    fetch "$BUILDROOT_URL" "buildroot-$BRVER.tar.xz" "$SHA256_BUILDROOT"
    [ -d "$LX/buildroot-$BRVER" ] || tar -C "$LX" -xf "$LX/buildroot-$BRVER.tar.xz"
    cp "$HERE/configs/buildroot_dp10_defconfig" "$LX/buildroot-$BRVER/configs/"
    mkdir -p "$BR_OUT"
    make -C "$LX/buildroot-$BRVER" O="$BR_OUT" buildroot_dp10_defconfig
    # rootfs のオーバーレイ(inittab など)は作業コピーの絶対パスが要るので、ここで足す
    echo "BR2_ROOTFS_OVERLAY=\"$HERE/rootfs-overlay\"" >> "$BR_OUT/.config"
    make -C "$BR_OUT" olddefconfig
    make -C "$BR_OUT" -j"$(nproc)"
}

# 展開済みソースに使った版・tarball・パッチの SHA-256 と、overlay のファイル名の一覧。
# prep_kernel が記録し、do_kernel が次のビルドで照合する。版・tarball・パッチが違えば、
# 古いソースへ新しいパッチが当たらないままビルドが進むのを防ぐため、make clean が要ることを
# 表示して止める(自動では消さない)。overlay は毎回同期するので中身の変更と追加では止めず、
# 同期では古いファイルが残る削除のときだけ止める。
prep_stamp() {
    echo "linux $KVER $SHA256_KERNEL"
    (cd "$HERE" && find patches -type f | LC_ALL=C sort | xargs sha256sum)
}

overlay_files() {
    (cd "$HERE" && find overlay -type f | LC_ALL=C sort)
}

write_prep_stamp() {
    { prep_stamp; echo "overlay-files:"; overlay_files; } > "$(dirname "$KSRC")/.prep-stamp"
}

check_prep_stamp() {
    local stamp_file="$(dirname "$KSRC")/.prep-stamp" now recorded missing
    if [ ! -f "$stamp_file" ]; then
        echo "展開済みのカーネルソース($KSRC)の記録($stamp_file)がありません。展開が途中で失敗したか、記録の無い古いソースです" >&2
        echo "make clean してから、もう一度実行してください(自動では消しません)" >&2
        exit 1
    fi
    now=$(prep_stamp)
    recorded=$(sed '/^overlay-files:$/,$d' "$stamp_file")
    if [ "$now" != "$recorded" ]; then
        echo "展開済みのカーネルソース($KSRC)に使った版・tarball・パッチが、今のものと違います:" >&2
        diff <(echo "$recorded") <(echo "$now") >&2 || true
        echo "make clean してから、もう一度実行してください(自動では消しません)" >&2
        exit 1
    fi
    missing=$(LC_ALL=C comm -23 <(sed -n '/^overlay-files:$/,$p' "$stamp_file" | tail -n +2) <(overlay_files))
    if [ -n "$missing" ]; then
        echo "overlay から消えたファイルが、展開済みのカーネルソース($KSRC)に残っています:" >&2
        echo "$missing" >&2
        echo "make clean してから、もう一度実行してください(自動では消しません)" >&2
        exit 1
    fi
}

# dp10.fragment の各行が最終の .config に残ったか確かめる。残っていなければ、
# 依存関係で落とされた設定に気付かないままビルドが進むので、行を表示して止める。
check_fragment() {
    local config=$1 line missing=0
    while IFS= read -r line; do
        case $line in
            CONFIG_*=*)
                grep -qxF "$line" "$config" || { echo "dp10.fragment の行が .config に残っていません: $line" >&2; missing=1; }
                ;;
            '# CONFIG_'*' is not set')
                grep -qxF "$line" "$config" || { echo "dp10.fragment の行が .config に残っていません: $line" >&2; missing=1; }
                ;;
        esac
    done < "$HERE/configs/dp10.fragment"
    [ "$missing" -eq 0 ] || exit 1
}

prep_kernel() {
    # 記録は最後まで終わってから書く。途中で失敗したら記録の無いままにし、次の実行で
    # 不完全なソースのままビルドが進まないようにする(前の記録も先に消す)
    rm -f "$(dirname "$KSRC")/.prep-stamp"
    fetch "$LINUX_URL" "linux-$KVER.tar.xz" "$SHA256_KERNEL"
    rm -rf "$KSRC"
    mkdir -p "$(dirname "$KSRC")"
    tar -C "$(dirname "$KSRC")" -xf "$LX/linux-$KVER.tar.xz"
    mv "$(dirname "$KSRC")/linux-$KVER" "$KSRC"
    cd "$KSRC"
    for p in "$HERE"/patches/*.patch; do patch -p1 -s < "$p"; done
    cp -a "$HERE/overlay/." "$KSRC/"
    write_prep_stamp
}

do_kernel() {
    [ -x "$BR_OUT/host/bin/sh4aeb-buildroot-linux-musl-gcc" ] || { echo "toolchain が無い: $BR_OUT(先に bash linux/build.sh toolchain。または LX に作成済みの場所を指定)" >&2; exit 1; }
    if [ -d "$KSRC/arch/sh/boards/mach-dp10" ]; then
        check_prep_stamp
    else
        prep_kernel
    fi
    cd "$KSRC"
    # overlay だけは、展開済みのソースへも毎回同期する(開発中の再ビルド)
    cp -a "$HERE/overlay/." "$KSRC/"
    write_prep_stamp
    export ARCH=sh CROSS_COMPILE="$BR_OUT/host/bin/sh4aeb-buildroot-linux-musl-"
    mkdir -p "$OUT"
    cp "$BR_OUT/images/rootfs.cpio" "$OUT/rootfs.cpio"
    make O="$OUT/kbuild" tinyconfig
    "$KSRC/scripts/kconfig/merge_config.sh" -m -O "$OUT/kbuild" "$OUT/kbuild/.config" "$HERE/configs/dp10.fragment" > /dev/null
    echo "CONFIG_INITRAMFS_SOURCE=\"$OUT/rootfs.cpio\"" >> "$OUT/kbuild/.config"
    make O="$OUT/kbuild" olddefconfig
    check_fragment "$OUT/kbuild/.config"
    make O="$OUT/kbuild" -j"$(nproc)" vmlinux
    "${CROSS_COMPILE}objcopy" -O binary -R .note -R .comment -S "$OUT/kbuild/vmlinux" "$OUT/vmlinux.bin"
    ls -l "$OUT/vmlinux.bin"
}

do_kimg() {
    # vmlinux.bin(objcopy -O binary)は最初の節 .empty_zero_page(= _text)から始まる。ゼロページはその先頭の 4 KiB。エントリは _stext
    local nm=${BR_OUT}/host/bin/sh4aeb-buildroot-linux-musl-nm
    local text entry text_phys
    text=$($nm "$OUT/kbuild/vmlinux" | awk '$3=="_text"{print "0x"$1}')
    entry=$($nm "$OUT/kbuild/vmlinux" | awk '$3=="_stext"{print "0x"$1}')
    text_phys=$(printf '0x%08x' $(( text & 0x1fffffff )))
    python3 "$TOP/tools/mkkimg.py" "$OUT/vmlinux.bin" "$text_phys" "$entry" "$text_phys" "${KCMDLINE:-console=tty0 rdinit=/init}" "$OUT/dp10.kimg"
}

case $what in
    toolchain) do_toolchain ;;
    kernel) do_kernel ;;
    kimg) do_kimg ;;
    all) do_toolchain; do_kernel; do_kimg ;;
    *) echo "usage: $0 [toolchain|kernel|kimg|all]"; exit 2 ;;
esac
