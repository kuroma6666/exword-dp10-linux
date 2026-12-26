# dp10-linux

CASIO EX-word DATAPLUS 10 の XD-Y6500 と XD-JTY6030 で、移植した Linux 6.18.65 をアドイン `.d01` から起動するための物を置く。

- 機種のファームウェア識別子は、XD-Y6500 が CY761、XD-JTY6030 が CY762。
- 置く物は次のとおり。
  - ローダ。
  - カーネルのボード定義。ボード対応 `mach-dp10` を追加した。
  - 機種・FW 版の照合。
  - 設計メモ。

## 構成

| ディレクトリ | 内容 | ライセンス |
|---|---|---|
| `linux/` | Linux 6.18.65 向けの SH-4A ボード `mach-dp10`、Buildroot の設定、カーネルの設定の差分、ビルドスクリプト。`overlay/` は追加ファイル。`patches/` は Kconfig、Makefile、USB のドライバ（`r8a66597-udc`）の差分 | GPL-2.0-only。`LICENSE` |
| `loader/` | アドインのローダ。`stage1/` はステージ 1、`stage2/` はステージ 2、`payload/` はカーネル起動のペイロード。変種は下に書く | MIT。`LICENSE-MIT` |
| `include/dp10/` | ローダが共有するヘッダ。メモリマップ、bootinfo と kimg ヘッダ、機種・FW 版を読むだけで確かめる関数の宣言。ローダはステージ 1・ステージ 2・ペイロード。参照は `#include <dp10/boot.h>` の形 | MIT。`LICENSE-MIT` |
| `tools/` | kimg のヘッダを付ける `mkkimg.py`。画面のフォントの表を字形の絵から作る `gen_font5x7.py`。`make clean` の削除を行う `guarded_rm.sh` | MIT。`LICENSE-MIT` |
| 最上位の `Makefile`、`.gitattributes`、`.gitignore`、`docs/linux/design/render.sh` | ビルドの入口、リポジトリの設定、図を作るスクリプト | 最上位の `Makefile` は MIT。`LICENSE-MIT`。ほかは GPL-2.0-only |
| `README.md`、`CODE.md`、`CONTRIBUTING.md`、`AGENTS.md`、`CLAUDE.md` | 入口の文書、貢献と AI の利用の方針、エージェント向けの指示 | CC BY 4.0。`LICENSE-docs` |
| `third_party/` | 外部の依存の一覧 `DEPENDENCIES.md`。取得物の版・チェックサム `deps.lock`。写して持つものを置く場所。今は無い | 文章は CC BY 4.0。`DEPENDENCIES.md` と `README.md`。`LICENSE-docs`。`deps.lock` は MIT。`LICENSE-MIT`。この一覧のライセンスは、列挙した第三者のものには及ばない。第三者のものは Linux、Buildroot など |
| `.github/workflows/check.yml` | CI。SDK の要らない検査と、ツールチェーンからカーネルまでのビルド | MIT。`LICENSE-MIT` |
| `docs/linux/` | 起動プロトコル、ハードウェアのノート、カーネルの読み込み、移植の要約、キーマップ、設計図。設計図は PlantUML と SVG | CC BY 4.0。`LICENSE-docs` |
| `docs/spec/` | アドインの実行環境、SoC の同定、基板の写真 | CC BY 4.0。`LICENSE-docs` |

`loader/` の変種:

- `dp10ldk`: R4 の kimg から起動する。機種と FW 版を照合しない。`make loader-dev` でだけ作る。
- `dp10ldg`: SD のファイルを読んで起動する。機種と FW 版を照合しない。`make loader-dev` でだけ作る。
- `dp10ldh`: `dp10ldg` に、機種・FW 版の照合を足した版。`make loader` と `make all` で作るのはこれだけ。
  - 照合は `loader/stage1/ldr_gate.h` にある。

## AI が生成したコードを含む

- このリポジトリのコードと文書は、AI（Claude）が生成した部分を含む。
  - 所有者が公開前に確認した範囲は次のとおり。
    - README と文書の主張。
    - 逆アセンブル由来に見える箇所。
    - 載せた定数。
    - 写真。
    - 免責。
  - 全ファイルを人が通読したわけではない。
  - 動作と内容の正しさの保証は無い。
- 特に次の 2 つは、使う前に、実機で確かめた範囲を確かめること。
  - `loader/`。ローダ。誤ると本体の起動を妨げる。
  - `linux/overlay/`。ハードウェアのレジスタを書く。
  - 確かめる先は、各文書の「実機で確かめたこと」「実機で確かめていないこと」。
- ローダ `dp10ldh` が持つ機種・FW 版の照合は、別の機種や旧世代（DP9）で試すときの防護である。
  - 目的は、別の機種で動かして本体を壊すことを減らすことである。保証ではない。
  - 表に無い版で働いたことを実機で見たのは 1 例だけである。
    - 1 例は XD-JTY6030 である。
  - DP9 では動かしていない。
  - 照合の表の値は次のとおり。
    - 実機で読んだ番地・機種コード・バイト和・日時。
    - OS の入口の先頭 12 バイト。3 語。DP10 世代かの判定に使う署名。
    - サービス表の先頭 4 語。
    - ヘッダの形式を見分ける署名の文字列。
  - これら以外の本体の内容は含まない。

Linux 本体のソースは含めない。
カーネルのバイナリも配らない。各自でビルドする。

- 外部の依存の版・取得元・sha256・ライセンスは、[`third_party/DEPENDENCIES.md`](third_party/DEPENDENCIES.md) と `third_party/deps.lock` にある。
- `linux/build.sh` が kernel.org から `linux-6.18.65.tar.xz` を取得し、`patches/` と `overlay/` を当てる。
- Buildroot 2026.08.2 も同様に取得する。

## ビルドの前提

- Linux 側: WSL の Ubuntu など。
  - 必要な物は、ネットワーク、gcc、make、python3、rsync。
- ローダ側: devkitSH4 の `sh-elf-gcc` と `elf2d01`。
  - brijohn の buildscripts が作る devkitSH4 を `/opt/exword/devkitPro` に置く前提。
  - 起動コードとリンカスクリプトは自前である。
    - `loader/stage1/loader_start.S`、`loader.ld`。
    - SDK の crt0 は使わない。
- ローダは libdataplus・libgraphics・newlib・libgcc をリンクしない。`-nostdlib`。
  - この方針を変える場合は、先にそのライブラリのライセンスを確かめる。
  - libdataplus と buildscripts は、2026-12 時点でライセンスの記載が無い。
- ビルドの入口は最上位の `Makefile`:
  - `make loader`: 照合つきローダ `dp10ldh.d01` だけを `$(O)/loader` に作る。
    - 以前のビルドの `dp10ldk.d01` と `dp10ldg.d01` は残る。`make clean` で消す。
  - `make loader-dev`: 照合なしローダ `dp10ldk.d01` と `dp10ldg.d01` を `$(O)/loader` に作る。機種と FW 版を照合しない。開発用。
  - `make kernel`: Linux カーネル。`linux/build.sh`。
    - 初回は Buildroot の toolchain を作るので 1 時間前後。
    - `linux/configs/dp10.fragment` の各行が最終の `.config` に残らなければ、その行を表示して止まる。
    - 展開済みのカーネルソースに使った版・tarball・`linux/patches/` の SHA-256 を記録し、次のビルドで違えば、違う箇所と `make clean` が要ることを表示して止まる。パッチの適用が途中で失敗したソースなど、記録の無いソースがあるときも止まる。自動では消さない。`linux/overlay/` は毎回同期するので中身の変更と追加では止まらず、overlay から消えたファイルが展開済みソースに残るときだけ、その名前を表示して止まる。
    - `make kimg` は kimg `$(LX)/out/dp10.kimg` を作る。
  - `make all`: `loader` と `kimg`。
  - `make clean`: ローダとカーネルの成果物、展開済みのカーネルソースを消す。
  - `make distclean`: `$(O)` 全体を消す。
  - `make clean` は `O` か `LX`、`make distclean` は `O` が、リポジトリかホームと同じ、またはそれを含む場所なら、消さずに止まる。シンボリックリンクをたどった実際の場所で比べる。`-` か `~` で始まる指定でも止まる。
  - `make check-kimg-header`: kimg のヘッダの検査を、ホストの gcc で試験する。SDK は要らない。
- 環境変数:

| 変数 | 既定 | 意味 |
|---|---|---|
| `EXWORD` | `/opt/exword` | SDK のルート。devkitSH4 は `$EXWORD/devkitPro/devkitSH4`、elf2d01 は `$EXWORD/devkitPro/tools/bin`。コンパイラとツールの場所としてだけ使い、何も書かない |
| `O` | `<リポジトリの最上位>/build` | 成果物と作業物の出力先 |
| `LX` | `$(O)/linux` | Linux・Buildroot の取得物と toolchain の置き場。既存の toolchain を使い回すときに指定する |

- 画面表示用の 5x7 フォントは自作である。
  - 字形は `loader/stage1/font5x7.glyphs` に置く。
    - 1 字は、7 行 x 5 桁の `#` と `.` の絵。
  - `python3 tools/gen_font5x7.py` が `font5x7.c` の表を作る。
  - `make check-font` は、次が絵から作ったものと一致することを確かめる。`make loader` も同じ。
    - 表。
    - フォントマップと見本の SVG `docs/spec/images/font5x7-*.svg`。
  - 字形を直すときは、絵を直して再生成する。
  - 仕様は [docs/spec/font5x7.md](docs/spec/font5x7.md)。
- コードのコメントには、書かなかった理由や避けたものの理由（Why not）を書く。
  - 手順の言い直し（How）は書かない。
  - 例外は、カーネル側 `linux/overlay/` の kernel-doc 形式のコメント。Linux の慣習に従って残す。
- パスは空白を含まないこと。
  - インクルードのパスは、リポジトリの最上位から決まる絶対パス `-I$(TOP)/include`。
  - `../` は使わない。

## 含めないもの

- 次のものと、そこから起こしたデータ。
  - 本体のファームウェア。OS を含む。
  - 辞書。
  - フォント。
  - 画面の画像。
  - 実機のダンプ。
  - 起こしたデータは、逆アセンブル、文字列一覧、まとまったバイト列。
  - 例外は、版の表に載せた照合の定数だけ。
    - 載せた先は `include/dp10/gate.h`、`loader/stage1/ldr_gate.h`、`loader/stage1/dp10_gate.c` と、`docs/linux/linux-kernel-load.md` 9 節。
- 認証の鍵と手順、本体を書き換える経路の手順。
- 本体のソフトウェアやダンプを使う、実機外の検証用の環境と解析スクリプト。
- 貢献を受け取るときの詳しい範囲は、[CONTRIBUTING.md](CONTRIBUTING.md) の 2 節にある。

## 免責

- 非公式のプロジェクトで、CASIO とは関係ない。
- 実機で試す場合は自己責任で行う。
  - 本プロジェクトは故障を許容した検証機で動作を確かめた。
  - ローダはカーネルの最終位置に OS の領域を上書きする。OS へは戻れない。
  - 戻すにはリセット孔を押す。実機で確かめた方法。
  - 電池を抜く方法は試していない。
  - 復帰と内蔵ストレージの無傷は保証しない。
- 本体の内蔵ストレージやファームウェアを書き換えるコードは含めない。
