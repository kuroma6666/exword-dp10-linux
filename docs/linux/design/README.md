# DP10 の Linux とローダの設計図（PlantUML）

- 対象: XD-Y6500（DP10、CY761）と XD-JTY6030（CY762）で動いたもの。
  - 移植した Linux 6.18.65 + BusyBox。
  - それを起動するローダ。機種・FW 版の照合つきの `dp10ldh` を含む。
- 表記: 図の緑と橙の色（ステレオタイプ付き）は、実機で動かしたものと、そうでないものの区別である。
  - 根拠: 2 節
- 方針: 実装の今の姿を写す。
  - 実装と食い違う「あるべき姿」は描かない。
- 正本:
  - ADDIN の実行環境は [addin-environment.md](../../spec/addin-environment.md)。
  - 数値と手順の正本は、次の文書と、`loader/`・`linux/` のソース。
    - [linux-boot-protocol.md](../linux-boot-protocol.md)
    - [linux-port.md](../linux-port.md)
    - [linux-hw-notes.md](../linux-hw-notes.md)
    - [linux-kernel-load.md](../linux-kernel-load.md)
    - [dp10-keymap.md](../dp10-keymap.md)
  - 図は理解の索引である。
  - 食い違いがあれば、ソースを優先する。
- コード（`loader/`、`linux/`、`include/`）は本リポジトリにある。
  - 根拠: [CODE.md](../../../CODE.md)
- 本リポジトリは、本機への導入手順を扱わない。

## 目次

- [1. 結論](#1-結論)
- [2. 図の色](#2-図の色)
- [3. 図の一覧](#3-図の一覧)
- [4. 図ごとの説明](#4-図ごとの説明)
  - [4.1 図 1 全体構成](#41-図-1-全体構成)
  - [4.2 図 2 起動シーケンス](#42-図-2-起動シーケンス)
  - [4.3 図 3 ローダの状態機械](#43-図-3-ローダの状態機械)
  - [4.4 図 4 メモリ配置](#44-図-4-メモリ配置)
  - [4.5 図 5 ブートプロトコル](#45-図-5-ブートプロトコル)
  - [4.6 図 7 キー入力](#46-図-7-キー入力)
- [5. 図を読むときの注意](#5-図を読むときの注意)
- [6. 描画と更新の手順](#6-描画と更新の手順)
- [7. 却下した案](#7-却下した案)

## 1. 結論

- 設計は 4 層で説明できる。根拠: 図 1、図 2
  - 公式 OS（起動コード・OS・ADDIN 機構）が、`.d01` を TLB 窓で呼ぶ。
  - ローダ（ステージ 1・ステージ 2・kboot）が、OS の割込み・MMU・キャッシュを止めて、カーネルを最終位置へ写す。
  - Linux のボード定義（`mach-dp10`）が、HW を直接操作する。
  - initramfs の BusyBox が、`sh` を出す。
- 実機で動いたのは、ローダ `dp10ldg` / `dp10ldh` が SD のルートの `dp10kern.bin` を読んで、Linux が `dp10#` まで起動した経路である。
  - 根拠: 図 2
  - `dp10ldh` は、起動の前に機種・FW 版を照合する。
    - 一致しなければ、R4 へ書かずに OS へ戻る。版不明の DP10 形では、戻る前に VRAM へ赤い 1 行を描くことがある。条件は [linux-kernel-load.md](../linux-kernel-load.md) 9.1 節。
    - OS へ戻る戻り値は常に -2。
  - R4 への書込みの前後にコミット点を置く。
    - それより後の失敗では、OS へ戻らず止まる。
    - 根拠: 図 2・図 3
  - キー入力は、20 ms のポーリングで `ls` が打てた範囲だけが実機で動いた。
    - 割込みで読む構成は停止した。
    - 根拠: 図 7
  - SD は、実装がない。
  - タッチは、既定のカーネルでは使わない。実験用の設定は実機で未確認。
    - 根拠: 図 1
- ローダが OS へ戻れる区間は、次のとおり。
  - `dp10ldg` では、割込みを禁止する直前まで。
  - `dp10ldh` では、R4 へ最初に書く直前まで。
  - それ以降は、戻る経路がない。
- 復帰の方法は、リセット孔を押す方法だけを、実機で確かめた。
  - カーネルとローダが固まった場面で確かめた。
  - 止まった後（`RESET REQUIRED`）の復帰は、未確認。
  - 電池抜きは、未試験。
  - 根拠: 図 3
- カーネルは bootinfo を受け取らない。
  - kboot は `entry()` を引数なしで呼ぶ。
  - RAM 容量はカーネルの CONFIG。
  - コマンドラインとゼロページは kboot が書く。
  - 根拠: 図 5
- キーのドライバは、20 ms ごとのポーリングだけで、割込みを使わない。

## 2. 図の色

| 色 | ステレオタイプ | 意味 |
|---|---|---|
| 緑 | `<<実機で確認>>` | 実機の画面で動作を見た |
| 橙 | `<<未確認>>` | 実機で確かめていない。読みからの見立て、仮定、未実装、触らないものを含む |

## 3. 図の一覧

- 画面更新の図（図 6）は載せていない。
  - 画面更新に要る操作は、文章で書いた。
  - 根拠: [linux-hw-notes.md](../linux-hw-notes.md) 5 節
- ソースの構成の図（図 8a・8b）は載せていない。

| 図 | 種類 | ファイル（.puml / svg） | 要点 |
|---|---|---|---|
| 1 | コンポーネント図 | [components.puml](components.puml) / [svg](svg/components.svg) | 公式 OS・ローダ・Linux・initramfs と HW の対応。どの層がどの HW を R/W するか |
| 2 | シーケンス図 | [boot-sequence.puml](boot-sequence.puml) / [svg](svg/boot-sequence.svg) | メニュー選択から `dp10#` まで。照合（`dp10ldh`）、失敗の分岐、コミット点、本体の和の検査（BODY SUM）。失敗の分岐は RAM NG・OPEN NG・SIZE NG・READ NG・HDR NG |
| 3 | 状態図 | [loader-states.puml](loader-states.puml) / [svg](svg/loader-states.svg) | ステージ 1 → ステージ 2 → kboot の状態と、OS へ戻る戻り値 -1〜-12。`dp10ldh` は実際の戻り値が常に -2。照合の不一致、コミット点、止まる状態（HALT） |
| 4 | メモリ配置（表 + 別名） | [memory-map.puml](memory-map.puml) / [svg](svg/memory-map.svg) | 物理アドレスの帯、R1 の内訳、P0/P1/P2 の別名 |
| 5 | クラス図 | [boot-protocol.puml](boot-protocol.puml) / [svg](svg/boot-protocol.svg) | kimg ヘッダ、bootinfo、ゼロページ、入口の CPU 状態 |
| 7 | シーケンス図 | [key-sequence.puml](key-sequence.puml) / [svg](svg/key-sequence.svg) | キースキャナ → keys.c（20 ms ポーリング）→ input → VT → tty0 → sh |

- 共通の見た目は [style.puml](style.puml)。
  - 各図が `!include` する。
- 描画は [render.sh](render.sh)。

## 4. 図ごとの説明

### 4.1 図 1 全体構成

- 表すもの:
  - 4 層（公式 OS、ローダ、Linux、initramfs）の部品と、下段の HW ブロックの対応。
  - 矢印のラベルは R（読む）・W（書く）・RW。
  - ローダの層に、`dp10ldh` の照合がある。
    - `ldr_gate.h`、`include/dp10/gate.h`
    - 照合は OS の RAM を読むだけで、書かない。
- 根拠: [linux-port.md](../linux-port.md) 4 節、[linux-boot-protocol.md](../linux-boot-protocol.md) 4・9 節、[linux-hw-notes.md](../linux-hw-notes.md) 2〜7 節。
- 読み取れること:
  - ローダのステージ 2 だけが、次を行う。
    - SH-DMAC の停止。
    - INTC の全マスク。
    - A44D タイマの停止。
    - MMU の切断。
  - Linux は INTC（優先度・マスク解除）、A44D ch0/ch5、LCDC、キースキャナを使う。
  - Linux は RTC・MMCIF・CPG には書かない。
- 未確定:
  - SH-DMAC は橙。
    - DMAOR・CHCR の意味は、読みからの見立て。
    - 実機では「止めた後に Linux が起動した」ことしか分からない。
  - タッチは橙。
    - 実機では何も試しておらず、I2C の座標は未解析。
  - `clock-dp10.c` は橙。
    - cpu_clk 100MHz は仮値。
  - 段内の左右の並びは、自動レイアウトで決まる。
    - 読み順は矢印で追う。

### 4.2 図 2 起動シーケンス

- 表すもの: ユーザーがライブラリーでローダを選んでから、`dp10#` が出るまで。
  - `dp10ldh` の照合。
  - ステージ 1 の `kimg_load`。
    - RAM 検査、open、サイズ、コミット点の前のヘッダ検査、64 KiB ずつの read、SUM、ヘッダ検査、BODY SUM。
  - 各失敗で OS へ戻る分岐。
  - コミット点の後に止まる分岐。
- 根拠: `loader/stage1/loader.c`、`kimg_load.c`、`stage2/stage.S`、`payload/kboot.c`、[linux-kernel-load.md](../linux-kernel-load.md)、[linux-boot-protocol.md](../linux-boot-protocol.md) 4・9 節。
- 読み取れること:
  - `kimg_load` は、OS の画面更新と割込みの禁止より前に走る。
  - 割込みの禁止より後に戻る経路はない。
  - open は読み取り専用のモード 1 だけを使う。
  - 書込み系の OS サービスは呼ばない。
- 未確定:
  - `_stext` が SR・VBR・MMU を設定する詳細は、`head_32.S` の精読をしていない。
  - 内蔵の追加コンテンツからの読み込みは、未解明。
  - 失敗分岐のうち、実機で観測したのは次だけ。他は橙。
    - OPEN NG。
    - 照合の不一致。
    - BODY SUM NG の停止。

### 4.3 図 3 ローダの状態機械

- 表すもの:
  - ステージ 1 の状態。
    - `dp10ldh` の照合、コミット点の前の検査、COMMIT、BODY SUM の検査を含む。
  - ステージ 2 の 6 状態。
  - kboot の 3 状態。
  - 止まる状態（HALT）。
  - `main()` の戻り値。
    - -1: 初期化の呼び出し
    - -2: 長さ超過
    - -4: magic 不一致
    - -5: RAM NG
    - -6: OPEN NG
    - -7: SIZE NG
    - -8: READ NG
    - -9: HDR NG
    - -10: DP10 形でない
    - -12: 版が不明
    - -3 は到達しない。
  - `dp10ldh` は、OS へ返す値を常に -2 にする。
    - 戻り値の理由コードは引数に残す。
- 根拠: `loader.c`（-1〜-4、-10、-12）、`kimg_load.c`（-5〜-9）、`ldr_gate.h`、`stage2/stage.S`。[linux-boot-protocol.md](../linux-boot-protocol.md) 4 節。
- 未確定:
  - ステージ 2 のうち、DMAC・INTC・タイマ・キャッシュ破棄は橙。
    - レジスタの意味は、読みからの見立て。
  - NMI は BL=1 でも受け付けられる。

### 4.4 図 4 メモリ配置

- 表すもの:
  - 物理 0x0C000000 起点の帯。
    - カーネル最終位置 0x0C001000、VRAM 0x0CA00000、R1 0x0D800000、R4 0x0E500000〜0x0FF7FFFF。
  - R1 の内訳。
  - P0/P1/P2/P4 の別名と、ADDIN 窓（0x70000000 / 0x74000000）。
- 根拠: [linux-boot-protocol.md](../linux-boot-protocol.md) 2・9 節、[linux-kernel-load.md](../linux-kernel-load.md) 4・9 節。
  - R1 の内訳に、`dp10ldh` のヘッダ検査の一時置き場を足した。
  - 0x0D87F800〜、256 バイト。
- 未確定:
  - ADDIN 窓の物理の裏は、確かめていない。
    - ローダは P2 の別名で動くため、窓の物理に依存しない。
    - R1 や VRAM と重なれば壊れる。
  - RAM 64 MiB のうち、実機で確かめたのは R4（0x0FF7FFFF まで）の書込み・読戻しと別名なしだけである。
    - カーネルが表示する 65536K は `CONFIG_MEMORY_SIZE` の値で、実測ではない。
  - OS が使う領域の内訳は、図に載せていない。

### 4.5 図 5 ブートプロトコル

- 表すもの:
  - kimg ヘッダ。0x100 バイト。`+0x1C` の本体の和を含む。
  - `struct bootinfo`。0x80 バイト。v1 の kernel_* と、`dp10ldh` の BF_GATED・版 ID を含む。
  - Linux/SH のゼロページ。kboot が 0 クリアして、+0x100 にコマンドラインだけ書く。
  - kboot 入口と `_stext` 入口の CPU 状態。
  - ステージ 2 の後の周辺の状態。
- 根拠: `include/dp10/boot.h`（正本）、`tools/mkkimg.py`、[linux-boot-protocol.md](../linux-boot-protocol.md) 3・9 節。
- 読み取れること:
  - ローダのステージ 1 が、kimg ヘッダと R4 の本体から、bootinfo の kernel_* とコマンドラインを作る。
  - kboot がそれを読む。
  - カーネルは bootinfo を読まない。
    - bootinfo の ram_*・initrd_* は、診断・将来用。
- 未確定:
  - kboot 入口と `_stext` 入口の CPU 状態の値は、実機で読み出してはいない。橙。
  - 実機では、この状態から Linux が起動した。
  - `_stext` 入口の SR は kboot 側の約束で、カーネルが設定し直す。

### 4.6 図 7 キー入力

- 表すもの: キースキャナの走査結果（6 語）から `dp10-keys` が差分を取り、次へ届くまで。
  - input 層、VT のキーボード、tty0、BusyBox `sh`。
- 根拠: [dp10-keymap.md](../dp10-keymap.md) 1〜4 節、[linux-hw-notes.md](../linux-hw-notes.md) 4 節、`keys.c`。
- 読み取れること:
  - キーは、割込みを使わず 20 ms ごとのポーリングで読む。
  - 実機で、`ls` と `uname -a` が打てて実行された。
    - 確かめたのは、これらに使う小文字と決定だけ。空白と `-` は入力できたが、打ったキーは未特定。
- 未確定:
  - デバウンス。ソフトウェア側にない。
  - リピート。
  - 刻印との対応。
  - 走査位置の名前（`S<列>.<行>`）を付けた、役割の分からない 12 キー。
  - 割込みで読む構成が停止した原因。
  - 全キーの対応は、実機で確かめていない。
  - VT 以降は、Linux の一般的な経路。
    - kbd_event、tty の行規律。

## 5. 図を読むときの注意

| 項目 | 内容 |
|---|---|
| IRQ 番号 | Linux の IRQ は `INTEVT >> 5`。キー割込み 0xBE0 は 95、A44D ch0 の 0x9E0 は 79。ポーリング構成のキーは割込みを使わない |
| `Memory: 61472K/65536K` | 65536K は `CONFIG_MEMORY_SIZE` の値で、RAM の実測ではない。実機で確かめた RAM は R4 の検査だけ。根拠: 図 4 |
| bootinfo | `ram_base`・`ram_size`・`initrd_*` はカーネルに渡さない。カーネルは bootinfo を受け取らない。根拠: 図 5 |
| キーの数 | 50 キー。根拠: [dp10-keymap.md](../dp10-keymap.md) |

## 6. 描画と更新の手順

- 描画: `PLANTUML_JAR=... GRAPHVIZ_DOT=... bash docs/linux/design/render.sh`。
  - `svg/` に 6 枚を書く。
- 検証した版:
  - PlantUML 1.2024.3。GPL 版。[plantuml/plantuml のリリース](https://github.com/plantuml/plantuml/releases)
  - Graphviz 2.44.1。
  - Java 21。
  - jar と Graphviz は、リポジトリに入れない。
- フォント: 寸法は Meiryo で決まる。
  - SVG の font-family には、代替（Yu Gothic、Hiragino Sans、Noto Sans CJK JP、sans-serif）を足してある。
  - Windows 以外では、バックスラッシュの字形や文字幅が変わることがある。
- 更新規則: 実装を変えたら、該当する図を直す。
  - 図の緑・橙の色は、実機での動作の有無に合わせる。
- 公開方針: 図は自作の設計図である。
  - ファームウェア由来の画像・電子辞書のコンテンツを含まない。

## 7. 却下した案

| 案 | 却下の理由 |
|---|---|
| PlantUML 組込みのレイアウト（`!pragma layout smetana`）で Graphviz を使わない | 図 1 の線が重なり、読めなかった。Graphviz を使う |
| 図 1 の矢印を向き指定なしで引く | HW 側の枠が中段に入り、層の上下が崩れた。隠し辺と `-down->` で段を固定した |
| 図 4 を階層ノードの重ね置きで描く | アドレス帯の長さを表せず、緑・橙の色分けも難しい。表（creole）にセルの色で載せた |
