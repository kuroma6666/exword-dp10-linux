# third_party

本リポジトリの外から来たものの扱いの決まり。

- **写して持つもの**は `third_party/<名前>/` に置く。
  - 元のライセンス文を `LICENSE` に置く。
  - 出典（URL）・版・取得日・sha256 を書いた `README.md` を付ける。
  - GPL-2.0-only と両立しないものは置かない。
- **取りに行くもの**は、ビルドのときに取得する。
  - 対象は Linux カーネルと Buildroot。
  - 版・URL・sha256・ライセンスを [`deps.lock`](deps.lock) に書く。
    - `deps.lock` は機械で読める。`linux/build.sh` が読む。
  - 人が読む一覧は [`DEPENDENCIES.md`](DEPENDENCIES.md)。
- **ビルドに使うだけのもの**は、ソースも生成物も本リポジトリに入れない。
  - 対象は devkitSH4 と elf2d01。
  - 出力に入れない。`.d01` に入る第三者のコードは無い。
  - これも `DEPENDENCIES.md` に書く。
- 出所とライセンスを確かめられないものは、`third_party/` に置かない。
  - `DEPENDENCIES.md` の「判断待ち」に書く。

現在、`third_party/` の下に写して持つものは無い。
