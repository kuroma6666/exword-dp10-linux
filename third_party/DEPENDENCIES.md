# 外部の依存の一覧

- 日付: 2026-12-06
- ステータス: 確定

## 目次

- [取りに行くもの](#取りに行くもの)
- [ビルドに使うだけのもの](#ビルドに使うだけのもの)
- [参照だけしたもの](#参照だけしたもの)
- [画面のフォントの出所](#画面のフォントの出所)
- [判断待ち](#判断待ち)

## 取りに行くもの

- `linux/build.sh` が、`deps.lock` の値で取得し、sha256 を照合する。
- U-Boot は、`uboot/build.sh` が commit を指定して取得する。tarball の sha256 は無く、git の commit が整合性の担保である。
- 取得物はリポジトリに入れない。`$LX` に置く。

| 名前 | 版 | 取得元 | sha256 | ライセンス | 取得日・照合元 |
|---|---|---|---|---|---|
| Linux カーネル | 6.18.65 | <https://cdn.kernel.org/pub/linux/kernel/v6.x/linux-6.18.65.tar.xz> | `c92606f956f09dc50b5a0e2af9e86763fce27ada1647de97f8d1ac8cfc95801d` | GPL-2.0-only。Linux-syscall-note つき | 2026-11-30。<https://cdn.kernel.org/pub/linux/kernel/v6.x/sha256sums.asc> |
| U-Boot | v2027.01-rc4 | <https://source.denx.de/u-boot/u-boot.git>。commit `ddb50d58ee013903c11cb9a8f066cfe0b845b842` | なし。git の commit で固定する | GPL-2.0-or-later | 2026-12-08。`uboot/build.sh` が浅く取得する |
| Buildroot | 2026.08.2 | <https://buildroot.org/downloads/buildroot-2026.08.2.tar.xz> | `bc9497c8e3a734c277e541e2f7fcf9a6275dc92f75bd2f753b05981c54be8705` | GPL-2.0-or-later。パッケージごとに別のライセンスがある | 2026-11-30。<https://buildroot.org/downloads/buildroot-2026.08.2.tar.xz.sign> の SHA256 行 |

- Linux には、`linux/patches/` を当て、`linux/overlay/` を重ねる。
  - これらは本リポジトリのソースで GPL-2.0-only。
- U-Boot には、`uboot/patches/` の 0001 と 0002 を当てる。
  - 0003 は QEMU の確認用で、`uboot/qemu_r2d.sh` だけが当てる。
  - これらは本リポジトリのソースで、U-Boot と同じ GPL-2.0-or-later。
  - 例外は、`uboot/patches/0002-board-dp10.patch` が作る `arch/sh/dts/dp10.dts`。GPL-2.0-only。
  - `build/uboot/` に作る u-boot.bin は、GPL-2.0-only の `dp10.dts` を含むので GPL-2.0-only として扱う。配るときはソースの提供が要る。
- Buildroot は、次を作るだけに使う。
  - toolchain。sh4aeb + musl、静的リンク。
  - initramfs の rootfs。BusyBox。
- rootfs の中身のライセンスは、Buildroot が作る `legal-info` に従う。
  - 中身は BusyBox、musl。

## ビルドに使うだけのもの

ローダのビルドに使う。
**本リポジトリにも `.d01` にも、これらのコードは含まない。**

- 起動コードとリンカスクリプトは自前である。
- `-nostdlib`。

| 名前 | 使い方 | ライセンス | 備考 |
|---|---|---|---|
| devkitSH4 | コンパイラとリンカ。`EXWORD` の下に置く前提。既定は `/opt/exword`。sh-elf-gcc 8.3.0 と binutils | GPL-3.0-or-later。コンパイラ本体 | 出力にはライセンスが及ばない。根拠は GCC Runtime Library Exception と GPL の FAQ。libgcc はリンクしない |
| [elf2d01](https://github.com/brijohn/elf2d01) | ELF から `.d01` を作る | GPL-2.0。`COPYING` | ツール。出力は GPL の対象外 |
| [buildscripts](https://github.com/brijohn/buildscripts) | devkitSH4 を作るスクリプト | 記載なし | コードは使わない。メモリ配置の値の出典として `exword.ld` を参照しただけ |

## 参照だけしたもの

- コードを写していない。
- 値と手順の出典として文書に書く。

| 名前 | 参照した内容 | ライセンス |
|---|---|---|
| [libdataplus](https://github.com/brijohn/libdataplus) | OS の機能の呼び出し規約。リンクしない | 記載なし |
| [SMB-Chan/DOOM-DP9](https://github.com/SMB-Chan/DOOM-DP9) | 旧世代向けのアドインの README と `sdk_patches/` | 本リポジトリは確認していない |

## 画面のフォントの出所

画面表示用の 5x7 フォントは、自作の字形である。

- 字形の元は `loader/stage1/font5x7.glyphs`。
- `loader/stage1/font5x7.c` は、`tools/gen_font5x7.py` が作る表。
- 描き手は、既存のフォントの表を見ていない。白紙から新しく描いた。
  - 描き手の申告による。
- 以前の表は、置き換えた。
  - 広く流通している 5x7 の表と、字形が多く一致した。
  - 出所とライセンスを確認できなかった。

## 判断待ち

なし。
