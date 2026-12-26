# Dataplux

CASIO EX-word DATAPLUS（DP1〜DP10）向けの Linux の移植である。
現在の対応は DATAPLUS 10 である。

文書・設計図・コードの公開リポジトリである。
CASIO EX-word DATAPLUS 10 で、Linux の移植を、アドイン `.d01` から起動する。

- 機種は 2 台である。
  - XD-Y6500。ファームウェア識別子は CY761。
  - XD-JTY6030。ファームウェア識別子は CY762。
- 移植は Linux 6.18.65 である。
  - ビッグエンディアンの SH-4A 向けである。
  - ボード対応 `mach-dp10` を追加した。
- rootfs は BusyBox の initramfs である。
- コードの構成は [CODE.md](CODE.md) にある。
- 対象は手元の 2 台だけである。

![XD-Y6500 の画面に、Linux の起動ログと dp10# のプロンプトが出ている](docs/spec/images/h1-xd-y6500-linux-console.jpg)

写真の画面の `CPU: SH7734` は、Linux が PVR・PRR から選んで表示する名前である。
SoC の型番を断定するものではない。
型番は確定していない。
根拠: 下の「状態」の SoC の型番。

実機で確かめたこと。
根拠: [docs/linux/linux-port.md](docs/linux/linux-port.md) 2 節。

- ローダを本体のメニューから起動した。
  - SD のルートのカーネルのファイルを読んだ。
  - Linux が initramfs の BusyBox のシェルのプロンプト `dp10#` まで起動した。
  - 起動から約 6 秒の範囲である。
- fbcon が画面に出た。
- タイマ割込みでカーネルが進んだ。
  - `/proc/interrupts` の 79 番が 563 回だった。
- ローダの変種 `dp10ldh` は、2 台とも、照合を通って `dp10#` まで起動した。
  - 変種の内容は、機種・FW 版を照合してから起動する版である。
  - 対象は XD-Y6500 と XD-JTY6030 である。
  - XD-JTY6030 でも `ls` と `uname -a` が通った。
  - 日付は 2026-12-05 である。
  - 根拠: [linux-port.md](docs/linux/linux-port.md) 2 節、[linux-kernel-load.md](docs/linux/linux-kernel-load.md) 9 節。
- 本リポジトリのソースから作った `dp10ldh` は、2 台とも、Linux が `dp10#` まで起動するところまで動いた。
  - 日付は 2026-12-06 である。
  - 対象は XD-Y6500 と XD-JTY6030 である。
  - カーネルは試験用のビルドである。
    - 画面の書込みの最小化と、キー初期化の最小化を、別々に入れた。
  - 画面の最小化版は、XD-Y6500 で `dp10#` まで起動した。
    - 画面は崩れなかった。
  - キーの最小化版は、2 台で `dp10#` まで起動した。
    - `ls` を打てた。
  - 両方の最小化を入れた現在のソースのカーネルは、実機で動かしていない。
  - 2026-11-28 と 2026-12-05 の結果は、作業用のビルドのものである。
    - 公開ソースとの違いは [linux-kernel-load.md](docs/linux/linux-kernel-load.md) 9.4 節に書いた。
  - 根拠: [linux-port.md](docs/linux/linux-port.md) 2 節、[linux-hw-notes.md](docs/linux/linux-hw-notes.md) 5.3 節、[dp10-keymap.md](docs/linux/dp10-keymap.md) 4 節。
- キーは、起動時から 20 ms ごとのポーリングで読んだ。
  - 診断用の表示を出さない構成である。
  - 文字を入力でき、`ls` と `uname -a` を実行できた。
  - 日付は 2026-12-01 である。所有者が画面で見た。
  - 確かめたキーは、この 2 つのコマンドに使う小文字と決定だけである。空白と `-` は入力できたが、どのキーで打ったか記録が無く、キーは未特定である。
  - ほかのキーは確かめていない。

## 目次

- [対応機種（Current Supported DATAPLUS）](#対応機種current-supported-dataplus)
- [状態](#状態)
- [文書の案内](#文書の案内)
- [用語集](#用語集)
- [出典とライセンス](#出典とライセンス)
- [対象・範囲・方針](#対象範囲方針)
- [戻せなくなったとき](#戻せなくなったとき)
- [導入手順は扱わない](#導入手順は扱わない)
- [English summary](#english-summary)

## 対応機種（Current Supported DATAPLUS）

ローダは機種と FW 版を照合する。
表に無い機種・版では起動しない。

| 世代 | 機種 | FW | 状態 | 置き場 |
|---|---|---|---|---|
| DATAPLUS 10 | XD-Y6500 | CY761 | シェル `dp10#` まで起動した（2026-12-06） | `main` |
| DATAPLUS 10 | XD-JTY6030 | CY762 | シェル `dp10#` まで起動した（2026-12-06） | `main` |
| DATAPLUS 5 | XD-A4850 | CY120（OS 02.01） | プロトタイプ。シェルで `ls`・`echo` が動いた（2026-12-08） | `prototype/dp5` |

- 確かめたことと、確かめていないことは、[状態](#状態) にある。
  - DATAPLUS 5 は [dp5-port.md](https://github.com/kuroma6666/exword-dataplux/blob/prototype/dp5/docs/linux/dp5-port.md) の 3・4 節にある。
- ほかの世代（DATAPLUS 1〜4、6〜9）は未対応である。
- 対象は DATAPLUS 1〜10 の SH 世代である。
  - XD-SR 以降の Arm の世代は対象にしない。

## 状態

根拠は各文書の「実機で確かめたこと」「実機で確かめていないこと」の節にある。

### 確かめたこと

- 起動: ローダがカーネルのファイルを SD のルートから読み、Linux が `dp10#` まで起動した。
  - 根拠: [linux-port.md](docs/linux/linux-port.md) 2 節、[linux-kernel-load.md](docs/linux/linux-kernel-load.md) 7 節。
- コンソール: fbcon（66x40）に出力された。
  - 窓の指定を含む画面更新の手順で、崩れず表示された。
  - 根拠: [linux-port.md](docs/linux/linux-port.md) 2 節、[linux-hw-notes.md](docs/linux/linux-hw-notes.md) 5 節。
- OS のファイル API: 読み取り専用の open・サイズ取得・read・close が使えた。
  - XD-JTY6030 でも使えた。
  - 根拠: [linux-kernel-load.md](docs/linux/linux-kernel-load.md) 7 節と同 9 節。
- 照合つきローダ `dp10ldh`: 次の 3 つの経路を、XD-JTY6030 で見た。
  - 照合を通る経路。
  - SD が無いときに OS（ライブラリー）へ戻る経路。表示は `OPEN NG`。
  - 本体の和を壊したカーネルで、`RESET REQUIRED` を出して止まる経路。
  - 起動の前後で、SD への書込みは検出されなかった。
  - 上の 3 経路は 2026-12-05 の作業用ビルドで見た。
    - 公開ソースから作った版で動かしたのは、照合を通って起動する経路だけである。
    - `OPEN NG` と和の不一致で止まる経路は、公開版では動かしていない。
  - 根拠: [linux-kernel-load.md](docs/linux/linux-kernel-load.md) 9.4 節。
- 入口の戻り値: OS が終了とみなすのは -2 だけである。
  - OS の呼び出し側を静的に確認した。
  - 2 機種の OS の像は全バイト同じである。
  - 実機は XD-JTY6030 である。
    - -2 を返す版は、ライブラリーへ戻った。
    - -12 を返す版は、固まった。
  - アドインは -2 を返すこと。
  - 根拠: [addin-environment.md](docs/spec/addin-environment.md) 4.3 節。

### 一部だけ確かめたこと

- キー: ポーリング構成で `ls` と `uname -a` が打てた。
  - 確かめたのは、これらに使う小文字と決定だけである。
    - 小文字は l s u n a m e である。
    - 空白と `-` は入力できたが、打ったキーは未特定である。
  - 全 50 キーのうち、ほかは確かめていない。
  - キー初期化の書込みを 3 本省いた構成は、2026-12-06 に試した。
    - 確かめたのは、`l`、`s` と決定だけである。
    - 割込みで読む経路は試していない。
  - 割込みで読む構成は、A キー 1 回で停止した。
    - 原因は分かっていない。
    - ポーリングで避けている。
  - 根拠: [dp10-keymap.md](docs/linux/dp10-keymap.md) 4・5 節。
- 割込み・タイマ: 割込み表だけでタイマ割込み（IRQ 79）が入り、カーネルが進んだ。
  - 32,768 Hz のクロックは仮定である。
  - 粗い一致しか無い。
  - 根拠: [linux-hw-notes.md](docs/linux/linux-hw-notes.md) 2・3 節。
- RAM: 0x0E500000〜0x0FF7FFFF の 26.5 MiB の範囲全体にわたって検査した（64 バイトごとに 1 語の書込み・読戻し。全語ではない）のは、2026-11-28 の XD-Y6500 と `dp10ldg` だけである。
  - 公開版の `dp10ldh` は、この範囲の 25 点を保存・復元しながら検査する。
    - 全域には書かない。
    - XD-JTY6030 も同じ範囲である。
  - RAM 全体 64 MiB は仮定である。
  - 根拠: [linux-port.md](docs/linux/linux-port.md) 4.2 節、[linux-boot-protocol.md](docs/linux/linux-boot-protocol.md)。
- SoC の型番: コア ID は SH7734 系と読める。
  - 周辺配置は SH7734 の公開アドレスと合わない。
  - 型番は確定していない。
  - 根拠: [soc-identification.md](docs/spec/soc-identification.md)。

### まだ確かめていないこと

- 画面とキーの最小化を両方入れたカーネル: 実機で動かしていない。
  - 画面の最小化は XD-Y6500 だけで確かめた。
  - 根拠: [linux-port.md](docs/linux/linux-port.md) 2 節。
- 照合つきローダの残り:
  - 止まった後の NMI とウォッチドッグ。
  - 表に無い機種・版での実機の動作。旧世代の DP9 を含む。
  - 根拠: [linux-kernel-load.md](docs/linux/linux-kernel-load.md) 9.5 節。
- 長時間の動作: 約 6 秒より長く動かしていない。
  - 画面の書込みを省いた版で 30 秒間画面が変わらなかった観測は、起動したことの確認ではない。
  - 根拠: [linux-port.md](docs/linux/linux-port.md) 2・7 節。
- 公開版ローダの失敗経路: 照合の不一致で戻る経路、`OPEN NG` で戻る経路、和の不一致で止まる経路は、2026-12-05 の作業用ビルドで見ただけである。
  - 根拠: [linux-kernel-load.md](docs/linux/linux-kernel-load.md) 9.4 節。
- キーの同定: 空白と `-` を打ったキー、b・symbol・S5.8・S6.8 の役割は未確認である。
  - 根拠: [dp10-keymap.md](docs/linux/dp10-keymap.md) 3・5 節。
- Linux からの SD: ローダは SD のルートから読めた。
  - Linux の SD ドライバは未実装である。
  - rootfs は initramfs のみである。
  - 根拠: [linux-port.md](docs/linux/linux-port.md) 7 節。
- タッチ: ドライバは未作成である。
  - 実機では何も試していない。
  - 根拠: [linux-hw-notes.md](docs/linux/linux-hw-notes.md) 7 節。
- 電源キー、電源・バックライト・RTC、FPU、ワンショットタイマ: 触っていない、または実機で動かしていない。
  - 根拠: [linux-port.md](docs/linux/linux-port.md) 7 節。

## 文書の案内

読みたい内容ごとの入口である。
図の番号と一覧は [docs/linux/design/README.md](docs/linux/design/README.md) にある。
貢献のしかたと AI の利用の方針は [CONTRIBUTING.md](CONTRIBUTING.md) にある。

### docs/linux: ローダと Linux

- [CODE.md](CODE.md): コードの構成、ビルドの前提、含めないもの、AI 生成のコードについての注記
- [docs/linux/linux-port.md](docs/linux/linux-port.md): カーネルのボード定義・ドライバ・initramfs の要約と、実機で確かめたこと
- [docs/linux/linux-boot-protocol.md](docs/linux/linux-boot-protocol.md): ローダがカーネルへ制御を渡す手順とブートプロトコル
- [docs/linux/linux-kernel-load.md](docs/linux/linux-kernel-load.md): カーネルのファイルを SD から読む部分と、機種・FW 版の照合つきローダ
  - 照合つきローダは 9 節にある。
- [docs/linux/linux-hw-notes.md](docs/linux/linux-hw-notes.md): 割込み・タイマ・キー・画面のハードウェア
- [docs/linux/dp10-keymap.md](docs/linux/dp10-keymap.md): キーボードドライバとキーマップ

### docs/linux/design: 設計図（PlantUML と SVG）

- [docs/linux/design/README.md](docs/linux/design/README.md): 図の凡例と一覧
- 図 1 [全体構成](docs/linux/design/svg/components.svg)
- 図 2 [起動シーケンス](docs/linux/design/svg/boot-sequence.svg)
- 図 3 [ローダの状態機械](docs/linux/design/svg/loader-states.svg)
- 図 4 [メモリ配置](docs/linux/design/svg/memory-map.svg)
- 図 5 [ブートプロトコル](docs/linux/design/svg/boot-protocol.svg)
- 図 7 [キー入力](docs/linux/design/svg/key-sequence.svg)

### docs/spec: 仕様

- [docs/spec/addin-environment.md](docs/spec/addin-environment.md): ローダが起動される `.d01` の実行環境
  - 入れ物、ロード先、OS の機能の呼び方、旧世代との違い。
- [docs/spec/soc-identification.md](docs/spec/soc-identification.md): PVR・CVR・PRR の実機読み出しと SH7734 との照合、基板の写真
- [docs/spec/font5x7.md](docs/spec/font5x7.md): ローダの画面フォント（5x7、95 字）の仕様
  - 格子、表の形式、設計方針、作り方、出所、フォントマップ。

## 用語集

| 語 | 意味 |
|---|---|
| `.d01` | 本体のメニューから起動される、アドインの実行ファイル形式。先頭 16 バイトが `CASIODICPLUGIN10` |
| アドイン、ADDIN、add-in | 本体の OS が起動する追加プログラム。本プロジェクトのローダもこの形である |
| ステージ 1 / ステージ 2、stage 1 / stage 2 | ローダの引き継ぎの 2 ステージ。ステージ 1 は OS の窓の上で動く C のコードで、割込みを禁止して置き場を準備する。ステージ 2 はアセンブラで、MMU を通らずに動き、周辺を止めてカーネルのブートローダ部へ飛ぶ |
| kboot | ステージ 2 の次に動く部分。カーネルのイメージを最終位置へ写して、カーネルへ制御を渡す |
| kimg | ローダが読むカーネルのイメージ形式。ヘッダ付き |
| P1 / P2 | SH の仮想アドレス帯。P1 は MMU を通らずキャッシュあり。P2 は MMU を通らずキャッシュなし |
| R1 / R4 | 本プロジェクトが使う RAM の置き場の呼び名。R1 はローダの 512 KiB。R4 はカーネルのイメージの段階配置先 |
| COB | チップを基板に直接載せて樹脂で封止する実装。本機の SoC は COB で、封止面に刻印が無い |
| PVR / CVR / PRR | SH-4A のプロセッサ版数・キャッシュ版数・製品版数のレジスタ。コア ID の同定に使った |
| fbcon / fbdev | Linux のフレームバッファ上のコンソールと、そのドライバの層 |
| initramfs | カーネルに内蔵した最小のルートファイルシステム。BusyBox の `sh` が入る |

## 出典とライセンス

本リポジトリの文書が根拠にしたのは、次の 3 つである。

- 本機の実機での観測。
- 本体のソフトウェアの静的な解析と、RAM の像の上での検証。
  - ダンプと逆アセンブルは、本リポジトリに含めない。
- 次の公開資料。
  - brijohn の EX-word 向け SDK。
    - [elf2d01](https://github.com/brijohn/elf2d01): `.d01` を作るツール。GPL-2.0。
    - [buildscripts](https://github.com/brijohn/buildscripts): devkitSH4 のビルド。
      - メモリ配置の値の出典として、リンカスクリプト `exword.ld` を参照した。
    - これらは、ローダのビルドに使う。
    - これらのコードは、本リポジトリにも `.d01` にも含まない。
  - [libdataplus](https://github.com/brijohn/libdataplus): OS の機能を呼ぶライブラリ。
    - ローダは使わない。リンクしない。
    - ローダは OS のサービスを自前のコードで呼ぶ。
  - [SMB-Chan/DOOM-DP9](https://github.com/SMB-Chan/DOOM-DP9): 旧世代向けのアドインの README と `sdk_patches/`。
    - 出典としてのみ参照する。
    - DP10 の資料ではない。
  - [Linux カーネル](https://www.kernel.org/): SH のアーキテクチャのソース。
    - ソースは <https://github.com/torvalds/linux> にある。
  - Renesas の SH7734 User's Manual: Hardware。公開 PDF。

ライセンス:

- 文章・図・写真は、クリエイティブ・コモンズ 表示 4.0 国際（CC BY 4.0）で提供する。
  - 対象は、`README.md`、`CODE.md`、`CONTRIBUTING.md`、`AGENTS.md`、`CLAUDE.md`、`third_party/DEPENDENCIES.md`、`third_party/README.md` と、`docs/` 配下である。
  - 条文の全文は `LICENSE-docs` にある。
- ローダ、共有ヘッダ、ツール、ビルドの入口は、MIT ライセンスで提供する。
  - 条文は、リポジトリ直下の `LICENSE-MIT` にある。
  - 対象は、`loader/`、`include/`、`tools/`、最上位の `Makefile`、`third_party/deps.lock`、CI の `.github/workflows/check.yml`。
  - ほかのアドインへ取り込みやすくするためである。
- `linux/` は、GPL-2.0-only で提供する。
  - 条文は、リポジトリ直下の `LICENSE`（GNU GPL v2 の本文）にある。
  - Linux カーネルに組み込むボード対応、ドライバ、パッチ、`linux/build.sh`、設定である。
- `.gitattributes`、`.gitignore`、`docs/linux/design/render.sh` は、GPL-2.0-only のままにする。
  - `third_party/` の一覧のライセンスは、列挙した第三者のものには及ばない。
    - 第三者のものは、Linux、Buildroot など。
- ローダの `.d01` は、`loader/` と `include/` のソースだけから作られる。
  - 第三者のライブラリを含まない。
    - libdataplus、libgraphics、newlib、libgcc。
  - 起動コード crt0 も含まない。
  - 起動コード `loader/stage1/loader_start.S` とリンカスクリプト `loader/stage1/loader.ld` は、自前で書いた。
  - `-nostdlib` で作り、未解決の参照は無い。
  - ビルドに使うコンパイラと `elf2d01` の出力には、それらのライセンスは及ばない。
    - コンパイラは devkitSH4 の gcc 8.3。
- 引用した第三者の資料は、それぞれのライセンスに従う。
  - 第三者の資料は、上記の SDK、DOOM-DP9、Linux カーネル、Renesas のマニュアルなど。
  - 本リポジトリのライセンスはそれらに及ばない。
- 写真に写る次のものは、各社の商標または著作物である。CC BY 4.0 の対象に含まれない。
  - 本体のロゴ・型番・印刷。辞書やコンテンツの題名を含む。
  - 部品のロゴ・刻印。
  - CC BY 4.0 が及ぶのは、撮影者（kuroma6666）が撮影して得た写真としての著作権の範囲である。
- 著作権者: kuroma6666（GitHub）。
  - CC BY 4.0 の表示は「kuroma6666」とする。
  - 可能ならこのリポジトリへのリンクを添える。

本リポジトリは、CASIO、brijohn、SMB-Chan、Renesas のいずれとも無関係である。
公認も共同でもない。

## 対象・範囲・方針

- 対象は手元の 2 台だけである。
  - XD-Y6500 は CY761。XD-JTY6030 は CY762。
  - ここで書く知見は、この 2 台から得た。
  - DATAPLUS 10 の他の機種や個体に当てはまるとは限らない。
  - カーネルの確認の大半は XD-Y6500 の結果である。
  - XD-JTY6030 で確かめたのは次のとおりである。
    - 照合つきローダの起動と `dp10#` までの到達、`ls`・`uname -a`（2026-12-05、作業用ビルド）。
    - 版の表に行が無いときに断って OS へ戻る経路、`OPEN NG` で OS へ戻る経路、和の不一致で止まる経路（2026-12-05、作業用ビルド）。
    - 入口が -12 を返す最初の版は、断った後に固まったこと（2026-12-05、作業用ビルド）。
    - OS のファイル API が使えたこと、起動の前後で SD への書込みが検出されなかったこと（2026-12-05、作業用ビルド）。
    - 公開ソースから作ったローダでの起動（2026-12-06）。
    - キー初期化を最小化した試験用カーネルでの起動と `ls`（2026-12-06）。
- ローダ `dp10ldh` は、起動の前に機種と FW 版を照合する。
  - 解析済みの 2 つの版以外では先へ進まず、本体へ戻る。
  - 版が不明な DP10 形では、戻る前に画面へ赤い 1 行を描く。
  - 目的は、別の機種で動かして本体を壊すことを減らすことである。保証ではない。
  - 表に無い版で働いたことを実機で見たのは 1 例だけである。
    - 1 例は XD-JTY6030 である。
  - 旧世代（DP9）では動かしていない。
  - 試す場合は自己責任である。
- 本機の動作を解析した。
  - 解析の手段は、公開資料の確認、実機の画面での観測、特権レジスタの読み出し、本体のソフトウェアの静的な解析、RAM の像の上での検証である。
  - 文書にしたのは、結果と、一般的・宣言的に書ける範囲だけである。
- 次のものは、配らない。本リポジトリに含めない。
  - 本体のファームウェア・ダンプ・辞書・フォント・本体のファームウェアの画面の画像。
    - 冒頭の写真は、移植した Linux の起動ログを写したものである。
  - 認証の鍵と手順。
  - 本体を書き換える経路の手順。
  - カーネルのバイナリ。各自でビルドする。
  - ただし、機種・FW 版の照合に使う短い定数は載せる。実機で読んだ事実の数値である。
    - 番地、機種コード、バイト和、日時。
    - OS の入口の先頭 12 バイト。
    - サービス表の先頭 4 語。
    - ヘッダの形式を見分ける署名の文字列。
- SoC の型番は確定していない。
  - コア ID は SH7734 系と読める。
  - 周辺の配置は SH7734 の公開アドレスと合わない。
  - 「SoC は SH7734 である」とは書かない。
  - 根拠: [soc-identification.md](docs/spec/soc-identification.md)。
- 非公式のプロジェクトである。CASIO とは無関係である。
- コードと文書は、AI（Claude）が生成した部分を含む。
  - 所有者が公開前に確認した範囲は次のとおり。
    - README と文書の主張。
    - 逆アセンブル由来に見える箇所。
    - 載せた定数。
    - 写真。
    - 免責。
  - 全ファイルを人が通読したわけではない。
  - 動作と内容の正しさの保証は無い。
  - 根拠: [CODE.md](CODE.md)。
- 自己責任で読み、自己責任で使うこと。保証はない。
  - 本プロジェクトは、故障を許容した検証機で動作を確かめた。
  - 文書の誤りや、文書にもとづく操作で生じた損害について、責任を負わない。

## 戻せなくなったとき

- 起動したカーネルは、OS の領域を上書きする。OS へ戻れない。
- 復帰は、リセット孔を押す方法を実機で確かめた。
  - 対象は、カーネルとローダが固まったとき。
  - カーネルの例は [dp10-keymap.md](docs/linux/dp10-keymap.md) 4 節にある。
- 電池を抜く方法は、実機で試していない。
- 止まった後の復帰も、明示の確認は無い。
  - 止まった後は `RESET REQUIRED`。
- 内蔵ストレージを書かないことは、コードの読みによる設計である。
  - 実機では観測していない。
  - SD への書込みは、XD-JTY6030 の 2 回の起動で検出されなかった。
- 復帰と無傷は保証しない。
- リセット孔と電池の位置は、機種ごとに異なりうる。取扱説明書で確かめること。


## 導入手順は扱わない

- 本リポジトリは、本機への導入手順を扱わない。
  - 導入手順は、アドインの送り方と認証。
- 本機の内蔵ストレージやファームウェアを書き換えるコードも含めない。
- 文書は、起動された後の動作と設計だけを述べる。
  - ローダが `.d01` の ADDIN であること。
  - カーネルのファイルを SD のルートから読むこと。

## English summary

- This repository holds documentation, design diagrams and code.
  - The code is the loader, the Linux board support and a shared model/firmware check. See `CODE.md`.
- It is for running a port of Linux 6.18.65 with a BusyBox initramfs, started from an add-in `.d01` loader.
  - The port is for big-endian SH-4A, with an added board support `mach-dp10`.
  - Two CASIO EX-word DATAPLUS 10 units are covered.
    - XD-Y6500, firmware CY761.
    - XD-JTY6030, firmware CY762.
- Current supported DATAPLUS:
  - DATAPLUS 10: XD-Y6500 (CY761) and XD-JTY6030 (CY762), on `main`. Boots to the `dp10#` shell.
  - DATAPLUS 5: XD-A4850 (CY120, OS 02.01), prototype on the `prototype/dp5` branch. Boots to a shell; `ls` and `echo` worked.
  - Other generations (DATAPLUS 1-4, 6-9) are not supported yet.
  - The scope is the SH generations, DATAPLUS 1-10. The later Arm models (XD-SR and after) are out of scope.
- Verified on those units:
  - A boot from a loader to the `dp10#` shell prompt on the framebuffer console.
    - About 6 seconds of runtime.
  - Timer interrupts.
  - Keyboard input by 20 ms polling from boot, with no diagnostic overlay.
    - Typing `ls` and `uname -a` worked.
    - Only the lowercase letters and Enter used by those two commands were confirmed.
    - Space and hyphen were typed, but which keys produced them was not recorded.
  - A stall seen when reading keys by interrupt is unexplained.
    - It is avoided by polling.
- The loader variant `dp10ldh` checks the model and firmware version before doing anything else.
  - The table holds two known versions.
  - It returns to the OS on a mismatch.
    - It draws one red line first when the unit looks like a DP10 but is not in the table.
  - It booted to the shell on both units.
  - The failure paths (unlisted firmware version, no SD card, checksum mismatch) were seen on 2026-12-05 with a work build, not with a build from the published sources.
  - The published-source build was only run on the successful boot path (2026-12-06).
  - The current kernel with both the screen and key minimizations has not been run on hardware.
  - An earlier build that returned -12 hung the XD-JTY6030.
  - A build that returned -2 went back to the library.
  - Other return values were not tried.
- Not verified:
  - Long runs.
  - SD access from Linux.
  - Touch.
  - Power key, backlight, RTC.
  - Most keys.
- The SoC part number is not determined.
  - The core ID reads as SH7734-family.
  - The peripheral layout does not match the public SH7734 addresses.
- We analyzed the device.
  - Means: public documents, observation on the device, privileged register reads, static analysis of the device software, and checks on a RAM image.
  - We do not distribute firmware, dumps, dictionaries, fonts, screen images, kernel binaries, authentication keys, or any install procedure.
  - Findings come from two units only.
- License:
  - Text is CC BY 4.0. See `LICENSE-docs`.
    - Text is `README.md`, `CODE.md`, `CONTRIBUTING.md`, `AGENTS.md`, `CLAUDE.md`, `third_party/DEPENDENCIES.md`, `third_party/README.md`, and the text, diagrams and photos under `docs/`.
  - Copyright kuroma6666.
  - The loader, shared headers, tools and top-level build entry are MIT. See `LICENSE-MIT`.
    - These are `loader/`, `include/`, `tools/`, the top-level `Makefile`, `third_party/deps.lock`, and the CI workflow `.github/workflows/check.yml`.
  - `linux/` is GPL-2.0-only. See `LICENSE`.
  - `.gitattributes`, `.gitignore`, `docs/linux/design/render.sh` stay GPL-2.0-only.
  - Quoted third-party material stays under its own licenses.
  - Logos and markings visible in the photos belong to their respective owners.
- Sources:
  - brijohn's SDK. elf2d01 and buildscripts are build tools. libdataplus is not used.
  - SMB-Chan/DOOM-DP9, as a reference only.
  - The Linux kernel.
- To contribute, see [CONTRIBUTING.md](CONTRIBUTING.md#contributing).
- This project is unofficial and unaffiliated with CASIO.
  - Use at your own risk, with no warranty.
