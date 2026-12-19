# uboot

`dp10ldh` の後ろで U-Boot を動かし、`bootm` で Linux を起動するための物。
**実機では未確認である。** 設計と結果は [docs/linux/dp10-uboot.md](../docs/linux/dp10-uboot.md)。

```
OS → dp10ldh → kboot → U-Boot（0x0C400000）→ bootm → Linux（0x0C001000）
```

- `dp10ldh` は変えない。kimg の本体を、Linux の代わりに「U-Boot と uImage」にする。
- U-Boot の本体は含めない。`build.sh` が upstream の commit を取得し、`patches/` を当てる。

| ファイル | 内容 | ライセンス |
|---|---|---|
| `patches/0001-sh-big-endian-and-skip-relocate.patch` | SH をビッグエンディアンで動かす汎用の修正と、SKIP_RELOCATE で `board_init_r` へ進む修正 | GPL-2.0-or-later |
| `patches/0002-board-dp10.patch` | DP10 のボード。`board/casio/dp10`、defconfig、DTS、タイマ A44D ch5、固定の RAM 量 | GPL-2.0-or-later。`arch/sh/dts/dp10.dts` だけは GPL-2.0-only |
| `patches/0003-r2dplus-big-endian-for-qemu.patch` | QEMU の r2d での段 1 用。DP10 のビルドには使わない | GPL-2.0-or-later |
| `build.sh` | U-Boot のビルドと kimg の作成 | MIT |
| `gen_font_header.py` | `loader/stage1/font5x7.c` から U-Boot 用のフォントのヘッダを作る | MIT |
| `mkubbody.py` | u-boot.bin と uImage を 1 つの本体にまとめる | MIT |
| `qemu_r2d.sh` | QEMU の sh4eb（r2d）で、ビッグエンディアンの U-Boot が `=>` まで動くかを確かめる | MIT |

## 使い方

```
make toolchain && make kernel
make uboot          # build/uboot/out-dp10/u-boot.bin
make kimg-uboot     # build/uboot/img/ub-dp10.kimg
```

- 変数 `O`、`LX` は最上位の `Makefile` と同じ。
- `ub-dp10.kimg` を、`dp10kern.bin` の代わりに SD に置くと `dp10ldh` が読む。実機で試す前に、[docs/linux/dp10-uboot.md](../docs/linux/dp10-uboot.md) の 8 節を読むこと。
- 試験用に、`.config` を替えた変種を作れる。`EXTRA_CONFIG='s/^CONFIG_BOOTDELAY=.*/CONFIG_BOOTDELAY=40/' bash uboot/build.sh uboot`。
