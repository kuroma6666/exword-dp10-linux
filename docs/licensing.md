# 出典とライセンス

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
