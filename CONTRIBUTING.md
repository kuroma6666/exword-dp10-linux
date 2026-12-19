# 貢献のしかた

[English](#contributing)

Issue と PR は、日本語でも英語でもかまいません。
AI を使うときは、[AI の利用方針](AI_POLICY.md) も読んでください。

## 始める前に

- 対象の機種と FW 版は、[README](README.md) の「対象・範囲・方針」にあります。
- 大きな変更は、先に Issue で相談してください。
- 1 つの PR には、1 つの目的の変更だけを入れてください。
- ビルドの前提と方法は、[CODE.md](CODE.md) の「ビルドの前提」にあります。
  - `make loader`: ローダを作る。フォントの表の検査を含む。
  - `make kernel`: カーネルを作る。初回は 1 時間前後かかる。
- 実機で試すかどうかは、各自の判断と責任です。動かしていなくても、そう書いてあれば PR を出せます。

## 含めないもの

次のものは、Issue・PR・コメント・添付・commit の履歴のどこにも入れないでください。
主な理由は、権利者の著作物と、保護の仕組みを回避する手段を配らないためです。

- 本体のファームウェア、ダンプ、辞書、フォント、本体のファームウェアの画面の画像
- 上のものから起こしたデータ
  - 逆アセンブル、逆コンパイルの結果、文字列一覧、まとまったバイト列
  - それを人や AI が書き直したもの。別の言語や擬似コードへ移したもの、処理の手順を逐次なぞった文章を含む
  - 例外は、機種・FW 版の照合に使う短い定数だけ
- 認証の鍵と手順、コピーや利用を制限する仕組みを回避するコードと手順
- 本体の内蔵ストレージやファームウェアを書き換えるコードと手順、導入手順
- 実機外の検証用の環境と、実機のダンプを前提にした解析スクリプト
- ビルド済みのカーネルのバイナリ。カーネルは配らず、各自でビルドする
- 秘密保持の約束がある資料や、流出した内部資料と、そこから得た情報

書いてよいものは、自分で書いたコードと、観測や解析で分かった動作・仕様（番号の対応、戻り値の意味など）を、自分の言葉や表で述べたものです。
迷うときは、中身を貼らずに Issue で聞いてください。
誤って入れたときは、すぐに Issue で知らせてください。中身も、その場所への直接のリンクも書かないでください。後の commit で消しても、履歴に残るためです。

## 解析を基にしたコード

この節は、この決まりを入れた後に受け取る貢献に適用します。

- ハードウェアや本体の動作に関わるコードは、何を根拠に書いたかを PR に書いてください。
  - 公開資料、実機やエミュレータでの観察、静的な解析（逆アセンブルなど）の別を書きます。
- 逆アセンブルや逆コンパイルの結果を読んで分かったことをコードにするときは、読む人と書く人を分けてください。
  1. 読んだ側は、動作と仕様だけを自分の言葉で文章にします。処理の手順は書き写しません。
  2. 書く側は、その文章と公開資料だけを見て書きます。
  - AI を使うときは、セッションを分けます。書く側のセッションから、逆アセンブルと、読んだ側の会話の記録を見られないようにしてください。
  - 仕様の文章は PR に付けてください。逆アセンブルは付けないでください。
- 公開資料か、入出力の観察だけを根拠にしたコードは、分けなくてかまいません。観察の方法を、ほかの人が試せるように書いてください。

## ライセンスと権利

- 貢献は、変更するファイルと同じライセンスで提供されるものとします。
  - `linux/` は GPL-2.0-only、`loader/`・`include/`・`tools/` は MIT、`docs/` と最上位の文書は CC BY 4.0 です。
  - 正確な範囲は、[README](README.md) の「出典とライセンス」にあります。
- 提出する人は、その内容をそのライセンスで提供する権利を持っていることを、確かめてください。
- 第三者のコード・文章・画像を使うときは、出所とライセンスを PR に書いてください。
  - ライセンスの記載が無いものは、公開されていても写さないでください。
  - GPL のコードを、MIT の `loader/`・`include/`・`tools/` へ写さないでください。Linux や Buildroot のコードも同じです。

---

# Contributing

Issues and PRs may be in Japanese or English.
If you use AI tools, please also read the [AI usage policy](AI_POLICY.md#ai-usage-policy).

- The covered models and firmware versions are listed in the [README](README.md#english-summary).
- Discuss large changes in an issue first. Keep each PR to one purpose.
- Build notes are in [CODE.md](CODE.md) (Japanese). `make loader` builds the loader and checks the font tables. `make kernel` takes about an hour the first time.
- Trying anything on a device is at your own risk. You may submit untested changes if you say they are untested.

## What not to include

Do not put any of the following in issues, PRs, comments, attachments or commit history.
The main reason is that we do not distribute the rights holders' works, or means of circumventing protection measures.

- Device firmware, dumps, dictionaries, fonts, or images of the stock firmware's screens
- Data derived from them: disassembly, decompiler output, string lists, sizable byte sequences, and any rewrite of these by a person or an AI, including ports to another language or pseudocode and prose that follows the original step by step. The only exception is the short constants used for the model/firmware check.
- Authentication keys or procedures, or code or procedures that circumvent copy or access controls
- Code or procedures that rewrite the internal storage or firmware, or install procedures
- Off-device test environments, or analysis scripts that depend on device dumps
- Prebuilt kernel binaries. We do not distribute the kernel; build it yourself
- Material under a confidentiality obligation, leaked internal material, or information taken from either

Code you wrote yourself is fine. So are behavior and specifications learned by observation or analysis (such as number mappings or the meaning of return values), described in your own words or tables.
If unsure, ask in an issue without pasting the material.
If you include something by mistake, open an issue right away, without pasting it again or linking directly to it: deleting it in a later commit leaves it in the history.

## Code based on analysis

This section applies to contributions received after this rule was added.

- For code that depends on hardware or device behavior, state in the PR what it is based on: public documents, observation on a device or emulator, or static analysis such as disassembly.
- To turn something learned from disassembly or decompiler output into code, separate the reader from the writer.
  1. The reader describes only the behavior and specification, in their own words, without transcribing the processing steps.
  2. The writer works only from that description and public documents.
  - With AI, use separate sessions. The writing session must not have access to the disassembly or to the reading session's conversation log.
  - Attach the description to the PR. Do not attach the disassembly.
- Code based only on public documents or on observing inputs and outputs needs no such separation. Describe how you observed it so that others can repeat it.

## License and rights

- Contributions are provided under the license of the files they change: `linux/` is GPL-2.0-only; `loader/`, `include/` and `tools/` are MIT; `docs/` and the top-level documents are CC BY 4.0. The README has the exact scope.
- Make sure you have the right to provide your contribution under that license.
- State the origin and license of any third-party material in the PR. Do not copy material that has no license, even if it is public. Do not copy GPL code, including Linux or Buildroot code, into the MIT directories.
