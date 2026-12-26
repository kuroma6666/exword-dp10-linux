# 現在地

- 日付: 2026-12-26（README から移した。中身は 2026-12-06 時点のまま）
- 対象: DATAPLUS 10（XD-Y6500、XD-JTY6030）。DATAPLUS 5 は [dp5-port.md](https://github.com/kuroma6666/exword-dataplux/blob/prototype/dp5/docs/linux/dp5-port.md) にある
- 対応機種の一覧: [README](../README.md#対応機種current-supported-dataplus)

## 目次

1. 実機で確かめた経過
2. 状態

## 1. 実機で確かめた経過

実機で確かめたこと。
根拠: [docs/linux/linux-port.md](linux/linux-port.md) 2 節。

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
  - 根拠: [linux-port.md](linux/linux-port.md) 2 節、[linux-kernel-load.md](linux/linux-kernel-load.md) 9 節。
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
    - 公開ソースとの違いは [linux-kernel-load.md](linux/linux-kernel-load.md) 9.4 節に書いた。
  - 根拠: [linux-port.md](linux/linux-port.md) 2 節、[linux-hw-notes.md](linux/linux-hw-notes.md) 5.3 節、[dp10-keymap.md](linux/dp10-keymap.md) 4 節。
- キーは、起動時から 20 ms ごとのポーリングで読んだ。
  - 診断用の表示を出さない構成である。
  - 文字を入力でき、`ls` と `uname -a` を実行できた。
  - 日付は 2026-12-01 である。所有者が画面で見た。
  - 確かめたキーは、この 2 つのコマンドに使う小文字と決定だけである。空白と `-` は入力できたが、どのキーで打ったか記録が無く、キーは未特定である。
  - ほかのキーは確かめていない。

## 2. 状態

根拠は各文書の「実機で確かめたこと」「実機で確かめていないこと」の節にある。

### 2.1 確かめたこと

- 起動: ローダがカーネルのファイルを SD のルートから読み、Linux が `dp10#` まで起動した。
  - 根拠: [linux-port.md](linux/linux-port.md) 2 節、[linux-kernel-load.md](linux/linux-kernel-load.md) 7 節。
- コンソール: fbcon（66x40）に出力された。
  - 窓の指定を含む画面更新の手順で、崩れず表示された。
  - 根拠: [linux-port.md](linux/linux-port.md) 2 節、[linux-hw-notes.md](linux/linux-hw-notes.md) 5 節。
- OS のファイル API: 読み取り専用の open・サイズ取得・read・close が使えた。
  - XD-JTY6030 でも使えた。
  - 根拠: [linux-kernel-load.md](linux/linux-kernel-load.md) 7 節と同 9 節。
- 照合つきローダ `dp10ldh`: 次の 3 つの経路を、XD-JTY6030 で見た。
  - 照合を通る経路。
  - SD が無いときに OS（ライブラリー）へ戻る経路。表示は `OPEN NG`。
  - 本体の和を壊したカーネルで、`RESET REQUIRED` を出して止まる経路。
  - 起動の前後で、SD への書込みは検出されなかった。
  - 上の 3 経路は 2026-12-05 の作業用ビルドで見た。
    - 公開ソースから作った版で動かしたのは、照合を通って起動する経路だけである。
    - `OPEN NG` と和の不一致で止まる経路は、公開版では動かしていない。
  - 根拠: [linux-kernel-load.md](linux/linux-kernel-load.md) 9.4 節。
- 入口の戻り値: OS が終了とみなすのは -2 だけである。
  - OS の呼び出し側を静的に確認した。
  - 2 機種の OS の像は全バイト同じである。
  - 実機は XD-JTY6030 である。
    - -2 を返す版は、ライブラリーへ戻った。
    - -12 を返す版は、固まった。
  - アドインは -2 を返すこと。
  - 根拠: [addin-environment.md](spec/addin-environment.md) 4.3 節。

### 2.2 一部だけ確かめたこと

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
  - 根拠: [dp10-keymap.md](linux/dp10-keymap.md) 4・5 節。
- 割込み・タイマ: 割込み表だけでタイマ割込み（IRQ 79）が入り、カーネルが進んだ。
  - 32,768 Hz のクロックは仮定である。
  - 粗い一致しか無い。
  - 根拠: [linux-hw-notes.md](linux/linux-hw-notes.md) 2・3 節。
- RAM: 0x0E500000〜0x0FF7FFFF の 26.5 MiB の範囲全体にわたって検査した（64 バイトごとに 1 語の書込み・読戻し。全語ではない）のは、2026-11-28 の XD-Y6500 と `dp10ldg` だけである。
  - 公開版の `dp10ldh` は、この範囲の 25 点を保存・復元しながら検査する。
    - 全域には書かない。
    - XD-JTY6030 も同じ範囲である。
  - RAM 全体 64 MiB は仮定である。
  - 根拠: [linux-port.md](linux/linux-port.md) 4.2 節、[linux-boot-protocol.md](linux/linux-boot-protocol.md)。
- SoC の型番: コア ID は SH7734 系と読める。
  - 周辺配置は SH7734 の公開アドレスと合わない。
  - 型番は確定していない。
  - 根拠: [soc-identification.md](spec/soc-identification.md)。

### 2.3 まだ確かめていないこと

- 画面とキーの最小化を両方入れたカーネル: 実機で動かしていない。
  - 画面の最小化は XD-Y6500 だけで確かめた。
  - 根拠: [linux-port.md](linux/linux-port.md) 2 節。
- 照合つきローダの残り:
  - 止まった後の NMI とウォッチドッグ。
  - 表に無い機種・版での実機の動作。旧世代の DP9 を含む。
  - 根拠: [linux-kernel-load.md](linux/linux-kernel-load.md) 9.5 節。
- 長時間の動作: 約 6 秒より長く動かしていない。
  - 画面の書込みを省いた版で 30 秒間画面が変わらなかった観測は、起動したことの確認ではない。
  - 根拠: [linux-port.md](linux/linux-port.md) 2・7 節。
- 公開版ローダの失敗経路: 照合の不一致で戻る経路、`OPEN NG` で戻る経路、和の不一致で止まる経路は、2026-12-05 の作業用ビルドで見ただけである。
  - 根拠: [linux-kernel-load.md](linux/linux-kernel-load.md) 9.4 節。
- キーの同定: 空白と `-` を打ったキー、b・symbol・S5.8・S6.8 の役割は未確認である。
  - 根拠: [dp10-keymap.md](linux/dp10-keymap.md) 3・5 節。
- Linux からの SD: ローダは SD のルートから読めた。
  - 既定のカーネルは SD を使わない。実験用の設定 `CONFIG_SH_DP10_SDHI` は、実機で確かめていない。
  - rootfs は initramfs のみである。
  - 根拠: [linux-port.md](linux/linux-port.md) 7 節。
- タッチ: ドライバは未作成である。
  - 実機では何も試していない。
  - 根拠: [linux-hw-notes.md](linux/linux-hw-notes.md) 7 節。
- 電源キー、電源・バックライト・RTC、FPU、ワンショットタイマ: 触っていない、または実機で動かしていない。
  - 根拠: [linux-port.md](linux/linux-port.md) 7 節。
