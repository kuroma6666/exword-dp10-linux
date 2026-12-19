# DP10 で U-Boot を動かし bootm で Linux を起動する

- 日付: 2026-12-08
- ステータス: エミュと QEMU で確かめた。実機では未確認
- 対象: `dp10ldh` の後ろに U-Boot を置く構成。XD-Y6500（CY761）と XD-JTY6030（CY762）を想定する。
- 関連: [linux-boot-protocol.md](linux-boot-protocol.md)、[linux-kernel-load.md](linux-kernel-load.md)、`uboot/`

## 目次

- [1. 結論](#1-結論)
- [2. 構成と理由](#2-構成と理由)
- [3. メモリ配置](#3-メモリ配置)
- [4. DP10 ボードの実装](#4-dp10-ボードの実装)
- [5. 確かめたこと](#5-確かめたこと)
- [6. MMIO 書込みの監査](#6-mmio-書込みの監査)
- [7. ビルドの手順](#7-ビルドの手順)
- [8. 未確認と限界](#8-未確認と限界)
- [9. ライセンスと出所](#9-ライセンスと出所)

## 1. 結論

- U-Boot を、ローダ `dp10ldh` を変えずに、kimg の本体として起動できる。
  - ビッグエンディアンの U-Boot（upstream v2027.01-rc4）が、エミュで画面に自前のコンソールを出し、`bootm` で Linux 6.18.65 を `dp10#` のシェルまで起動した。
  - `loader/` と `linux/` は変えていない。
- 実機では未確認である。
  - 確かめたのはエミュと QEMU だけである。
  - エミュは RAM・LCDC・キー・タイマの動きを実機に合わせた模型で、実機の結果の代わりにならない。
  - エミュは本リポジトリに含めない。
- 試験の結果は 5 節、MMIO の監査は 6 節、未確認の点は 8 節にある。

## 2. 構成と理由

```
OS → dp10ldh（照合・RAM 検査・kimg 読込み・コミット）→ kboot → U-Boot → bootm → Linux
```

- `dp10ldh` の照合・RAM 検査・コミットは OS が止まる前に要る。
  - U-Boot では置き換えられない。
  - そこで U-Boot を kimg の本体に載せ、`dp10ldh` に Linux の代わりに読ませる。
- 本体は、U-Boot と uImage を連結したものである。
  - `dp10ldh` は本体を固定の場所へ置いて U-Boot の入口へ飛ぶだけである。
  - kimg のヘッダは `dst=0x0C400000`、`entry=0x8C400000`、`zero_page=0`。欄は `include/dp10/boot.h` の `struct kimg_header` と同じで、`tools/mkkimg.py` が付ける。
- U-Boot の本体はリポジトリに入れない。
  - upstream の commit を固定して取得し、`uboot/patches/` を当てる。
  - ライセンスと差分の見通しのためである。
- 照合に使った版 ID は、bootinfo の `reserved[0]` から U-Boot が読み、カーネルのコマンドラインに `dp10gate=<id>` として渡す。

## 3. メモリ配置

| 領域 | 物理アドレス | 理由 |
|---|---|---|
| カーネル（ロード 0x8C001000、入口 0x8C002000） | 0x0C001000 から約 0x0C2A9000 | Linux の既存の配置のまま |
| gd・スタック・malloc | 0x0C380000 まで | `ram_size=0x380000` とし、カーネルの範囲の外に置く |
| U-Boot（TEXT_BASE） | 0x0C400000 | 長さ 0x80000 |
| uImage | 0x0C480000 | 本体の先頭から 0x80000 |
| 本体の終端 | 約 0x0C728040 | VRAM（0x0CA00000）より下 |

- 本体の置き場は、ローダの検査 `dst >= 0x0C000000` かつ `dst + size <= VRAM` に収まる。
- R1 と R4 には触れない。配置は [linux-boot-protocol.md](linux-boot-protocol.md) 2 節のメモリマップの外にある。

## 4. DP10 ボードの実装

- `CONFIG_SKIP_RELOCATE`。再配置しない。
  - SH では `board_init_r` へ進むのに `relocate_code` の経路が要る。`jump_to_copy` を直した（patch 0001）。
- `lowlevel_init` は空である。
  - CPG・FRQCR・PFC・クロック・BSC・SDRAM は書かない。
  - `dram_init` は固定値である。
- reset・mmc・sh_mmcif・net・PCI・IDE は持たない。
- タイマは A44D ch5。32768 Hz の下りカウンタとして使う。
- 画面は LCDC のテキストコンソールである。
  - 5x7 フォントの 2 倍。12x15 のセルで 43 桁 21 行。
  - 字形はローダと同じ `loader/stage1/font5x7.c` の表で、`uboot/build.sh` が U-Boot の木へヘッダとして作る。
  - 更新の手順は Linux の `lcd.c` と同じである。
- キーは A44B のポーリングである。約 20 ms 間隔。シフトと記号の層を持つ。
- コンソールは DM のシリアルドライバ `casio,dp10-console` である。
  - `clear_bss` がコンソールの開始より後に走るので、状態は `.data` に置く。
- `CONFIG_CMDLINE_EDITING` は切った。履歴の格納先が再配置なしでは使えず、Enter でクラッシュした。

## 5. 確かめたこと

| 段 | 内容 | 結果 |
|---|---|---|
| 1 | QEMU `sh4eb -M r2d` で、ビッグエンディアンの U-Boot（r2dplus と patch 0003）を起動する。`uboot/qemu_r2d.sh` | `=>` のプロンプトまで。シリアルの 2 本目に出力。この文書の作成時にも再実行して同じ結果を得た |
| 2 | エミュで `dp10ldh` から U-Boot の画面まで | `bootinfo: flags=3 gate id=1`、`BOARD: CASIO EX-word DP10`、`=>`。キー入力でコマンドを打てる |
| 3 | `bootm` で Linux | `dp10#` まで。カーネルのコマンドラインは `console=tty0 rdinit=/init dp10gate=1` |

- 段 2 と段 3 のエミュは、本リポジトリに含めない。
- サイズは、upstream の同じ commit から作り直して確かめた。
  - u-boot.bin は 135,310 バイト。
  - kimg は 3,310,196 バイト。本体は 3,309,940 バイト。
- バイト列の一致は、日時の埋込みがあるので取れない。

## 6. MMIO 書込みの監査

エミュの `--mmio-writes` の記録で、U-Boot が書く MMIO を調べた。

- 方法は、同じ kimg の本体の先頭を `bra .` に替えた空回りの版との差である。`dp10ldh` の分は差で消える。
- 許可の表は次のとおり。
  - LCDC: FE940000 から FE941FFF。
  - A44D ch5: A44D00D0 から A44D00DF。
  - A44B: A44B0000 から A44B001F。
- 結果は、許可外が 0 件である。
- U-Boot と Linux の全体の実行を Linux 単独の実行と比べると、U-Boot 側にだけ現れた番地は A44B の 8 個だけだった。
- DP10 の RAM の外への書込みを監視したが、U-Boot の命令からのものは無かった。
- 限界がある。
  - 監査用の変種は `bootm` の最後の段を通らない。
  - この段は printf と `dm_remove_devices_active` だけで、MMIO を書かないことをコードで確かめた。
  - 全体の実行との比較で補った。
- 監査の記録とスクリプトは、エミュ前提なので含めない。

## 7. ビルドの手順

前提は [CODE.md](../../CODE.md) のとおり。Linux の toolchain と、`make kernel` の成果物が要る。

```
make toolchain
make kernel
make uboot          # build/uboot/out-dp10/u-boot.bin
make kimg-uboot     # build/uboot/img/ub-dp10.kimg
bash uboot/qemu_r2d.sh   # 段 1。qemu-system-sh4eb が要る
```

- 作った kimg は、SD の `dp10kern.bin` の代わりに置けば、`dp10ldh` が読む。
- `make all` には含めない。
- `uboot/build.sh` は、既存の `$LX` の toolchain と成果物を読むだけで、書かない。

## 8. 未確認と限界

- 実機。
  - A44B のキー走査の電気的な副作用、LCDC の更新手順、A44D のカウンタ幅は、エミュでは実機と同じとは限らない。
- XD-JTY6030（CY762）で、本体の配置が BIOS の使う帯と重ならないこと。
  - 配置は、文書にあるメモリマップの外に取った。
  - CY762 の帯は実機で確かめていない。
- A44D ch5 が 32768 Hz であること。
  - 推定である。Linux 側の既存の使い方に合わせた。
- 本体の連結は、先頭 0x80000 に U-Boot を収める前提である。
  - u-boot.bin が 0x70000 を超えると `mkubbody.py` が止まる。

## 9. ライセンスと出所

- U-Boot は GPL-2.0-or-later である。
  - upstream は <https://source.denx.de/u-boot/u-boot.git>。基にした commit は `ddb50d58ee013903c11cb9a8f066cfe0b845b842`（v2027.01-rc4）。
  - 本リポジトリに置くのは `uboot/patches/` の差分だけである。差分は U-Boot と同じ GPL-2.0-or-later とする。
    - 例外は、`uboot/patches/0002-board-dp10.patch` が作る `arch/sh/dts/dp10.dts`。GPL-2.0-only である。
- `uboot/` のスクリプトは MIT である。
- 一覧は [third_party/DEPENDENCIES.md](../../third_party/DEPENDENCIES.md)。
