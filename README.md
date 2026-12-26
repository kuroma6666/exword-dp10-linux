# Dataplux

CASIO EX-word DATAPLUS（DP1〜DP10）向けの Linux の移植である。
Linux 6.18.65 を、アドイン `.d01` のローダから起動する。
rootfs は BusyBox の initramfs である。
CPU はビッグエンディアンの SH-4A（DATAPLUS 5〜10）で、機種ごとにボード対応（`mach-dp10` など）を足す。

![XD-Y6500 の画面に、Linux の起動ログと dp10# のプロンプトが出ている](docs/spec/images/h1-xd-y6500-linux-console.jpg)

写真の画面の `CPU: SH7734` は、Linux が PVR・PRR から選んで表示する名前である。
SoC の型番は確定していない（[soc-identification.md](docs/spec/soc-identification.md)）。

## 目次

- [対応機種（Current Supported DATAPLUS）](#対応機種current-supported-dataplus)
- [文書の案内](#文書の案内)
- [注意](#注意)
- [ライセンス](#ライセンス)
- [English summary](#english-summary)

## 対応機種（Current Supported DATAPLUS）

ローダは機種と FW 版を照合する。
表に無い機種・版では起動しない。

| 世代 | 機種 | FW | 状態 | 置き場 |
|---|---|---|---|---|
| DATAPLUS 10 | XD-Y6500 | CY761 | シェル `dp10#` まで起動した（2026-12-06） | `main` |
| DATAPLUS 10 | XD-JTY6030 | CY762 | シェル `dp10#` まで起動した（2026-12-06） | `main` |
| DATAPLUS 5 | XD-A4850 | CY120（OS 02.01） | プロトタイプ。シェルで `ls`・`echo` が動いた（2026-12-08） | `prototype/dp5` |

- 確かめたことと、確かめていないことは [docs/current.md](docs/current.md) にある。
  - DATAPLUS 5 は [dp5-port.md](https://github.com/kuroma6666/exword-dataplux/blob/prototype/dp5/docs/linux/dp5-port.md) の 3・4 節にある。
- ほかの世代（DATAPLUS 1〜4、6〜9）は未対応である。
- 対象は DATAPLUS 1〜10 の SH 世代である。
  - XD-SR 以降の Arm の世代は対象にしない。

## 文書の案内

- [docs/current.md](docs/current.md): 現在地。実機で確かめたこと、一部だけ確かめたこと、まだ確かめていないこと
- [docs/scope.md](docs/scope.md): 対象・範囲・方針、戻せなくなったとき、導入手順は扱わないこと
- [docs/licensing.md](docs/licensing.md): 出典とライセンス
- [docs/glossary.md](docs/glossary.md): 用語集
- [CODE.md](CODE.md): コードの構成、ビルドの前提、AI 生成のコードについての注記
- [CONTRIBUTING.md](CONTRIBUTING.md): 貢献のしかたと AI の利用の方針
- [docs/linux/linux-port.md](docs/linux/linux-port.md): カーネルのボード定義・ドライバ・initramfs と、実機で確かめたこと
- [docs/linux/linux-boot-protocol.md](docs/linux/linux-boot-protocol.md): ローダがカーネルへ制御を渡す手順
- [docs/linux/linux-kernel-load.md](docs/linux/linux-kernel-load.md): カーネルのファイルを SD から読む部分と、照合つきローダ（9 節）
- [docs/linux/linux-hw-notes.md](docs/linux/linux-hw-notes.md): 割込み・タイマ・キー・画面のハードウェア
- [docs/linux/dp10-keymap.md](docs/linux/dp10-keymap.md): キーボードドライバとキーマップ
- [docs/linux/design/README.md](docs/linux/design/README.md): 設計図（PlantUML と SVG）の凡例と一覧
- [docs/spec/addin-environment.md](docs/spec/addin-environment.md): ローダが起動される `.d01` の実行環境
- [docs/spec/soc-identification.md](docs/spec/soc-identification.md): PVR・CVR・PRR の実機読み出しと SoC の照合
- [docs/spec/font5x7.md](docs/spec/font5x7.md): ローダの画面フォント（5x7、95 字）

## 注意

- 非公式のプロジェクトである。CASIO とは無関係である。
- 自己責任で使うこと。保証は無い。
  - 起動したカーネルは OS の領域を上書きし、OS へ戻れない。復帰は [docs/scope.md](docs/scope.md#2-戻せなくなったとき) にある。
- ファームウェア・ダンプ・辞書・フォント・カーネルのバイナリ・導入手順は配らない（[docs/scope.md](docs/scope.md#1-対象範囲方針)）。
- コードと文書は、AI（Claude）が生成した部分を含む（[CODE.md](CODE.md)）。

## ライセンス

- 文章・図・写真: CC BY 4.0（`LICENSE-docs`）
- `loader/`、`include/`、`tools/` など: MIT（`LICENSE-MIT`）
- `linux/`: GPL-2.0-only（`LICENSE`）
- 範囲と例外は [docs/licensing.md](docs/licensing.md) にある。

## English summary

- Dataplux is a port of Linux 6.18.65 to CASIO EX-word DATAPLUS (DP1-DP10), started from an add-in `.d01` loader.
- Supported now: DATAPLUS 10 (XD-Y6500 CY761, XD-JTY6030 CY762) on `main`. DATAPLUS 5 (XD-A4850 CY120) is a prototype on the `prototype/dp5` branch.
- Other generations are not supported yet. The later Arm models (XD-SR and after) are out of scope.
- Unofficial and unaffiliated with CASIO. Use at your own risk, with no warranty.
- Details, verification status and licenses: [docs/english-summary.md](docs/english-summary.md).
