# 貢献のしかた

[English](#contributing)

## 1. 始め方

- Issue と PR は、日本語でも英語でもかまいません。
- 誤字などの小さな修正は、そのまま PR にしてください。大きな変更は、先に Issue で相談してください。
- 1 つの PR には、1 つの目的の変更だけを入れてください。
- PR の宛先は `main` です。DP5（XD-A4850）だけに関わる変更は、`prototype/dp5` へ出してください。
- ビルドの方法は [CODE.md](CODE.md) にあります。動かしていなくても、そう書けば PR を出せます。
- 実機で試すかどうかは、各自の判断と責任です。復帰は保証できません（[docs/scope.md](docs/scope.md#2-戻せなくなったとき)）。
- 所有者 1 人で管理しています。返事と取り込みは約束できません。

## 2. 含めないもの

次のものと、その入手先へのリンクや取得するコードを、Issue・PR・コメント・添付・commit のどこにも入れないでください。

- 本体のファームウェア、ダンプ、辞書、フォント、本体のファームウェアの画面の画像
- 上のものの逆アセンブル、逆コンパイルの結果、文字列一覧、まとまったバイト列。人や AI が、別の言語・擬似コード・文章に書き写したものも含みます
- 認証の鍵と手順、コピーや利用の制限を回避するコードと手順
- 本体の内蔵ストレージやファームウェアを書き換えるコードと手順、導入手順（アドインの送り方と認証）
- 本体のソフトウェアやダンプを使う、実機外の検証用の環境と解析スクリプト。使った環境の名前と結果は書いてかまいません
- このリポジトリのコードや、本体で動くものをビルドしたバイナリ。カーネルは配らず、各自でビルドします
- 秘密保持の約束がある資料、流出した資料と、そこから得た情報

書いてよいものは、次のとおりです。

- 自分で書いたコード。本体のソフトウェアやダンプを使わない試験と、汎用のエミュレータで動かすスクリプトを含みます
- 観測や解析で分かった動作・仕様を、自分の言葉や表で述べたもの。ハードウェアを動かすのに要るレジスタの値と順序を含みます
- 機種・FW 版の照合に使う短い定数。今ある欄と同じ種類と長さまでです
- 出典や開発の道具として、公開のリポジトリ・資料・配布ページを示すリンク。鍵、手順、上に挙げたものを直接指すリンクは除きます

写真・ログ・画面の記録からは、製造番号、ユーザー名、位置情報など、個人や個体を特定できる情報を消してください。

迷うときは、中身を貼らずに Issue で聞いてください。

## 3. 根拠と確認

- コードの根拠を PR に書いてください。公開資料、実機やエミュレータでの観察、静的な解析の別です。
- 実機・エミュレータ・静的確認を区別し、確かめていないことは「未確認」と書いてください。
- 逆アセンブルを基にコードを書くときは、読む人と書く人を分けることを勧めます。読む側は動作と仕様だけを文章にし、書く側はそれを見て書きます。AI なら、セッションを分けます。
  - 所有者を含む全員への推奨です。独立に書いたことを示しやすくするためで、権利の問題が無いことの保証ではありません。
  - AI のセッションを分けることが、人を分けることと同じ効果を持つとは、確かめられていません。

## 4. AI の利用

AI を使った貢献を歓迎します。このリポジトリのコードと文書も、AI（Claude）が生成した部分を含み、全ファイルを人が通読したわけではありません（[CODE.md](CODE.md)）。所有者の作業では、AI が書いて投稿し、AI だけがレビューした PR があります。今後は、その場合に PR へそう書きます。

外部からの貢献には、次をお願いします。

- まとまった部分を AI で作ったら、使った道具と範囲を PR に書いてください。誤字の修正と翻訳だけなら不要です。
- 出す前に人が全部読み、説明できるようにしてください。責任は、提出する人が負います。
- 人が確認していない Issue・PR・コメントを、エージェントに投稿させないでください。

## 5. ライセンス

- 貢献は、変更するファイルと同じライセンスで提供されます。新しいファイルは、置くディレクトリのライセンスに従います。範囲と例外は [docs/licensing.md](docs/licensing.md) にあります。提供する権利があることを確かめてください。
- 第三者のコード・文章・画像は、出所とライセンスを PR に書いてください。ライセンスの記載が無いものは写さないでください。
- GPL のコードを、MIT のファイル（`loader/`・`include/`・`tools/`・最上位の `Makefile` など）へ写さないでください。

## 6. 連絡と対応

権利についての連絡:

- [Issue](https://github.com/kuroma6666/exword-dataplux/issues) で、対象のファイルと、どの権利についてかを知らせてください。公開の場なので、公開できない内容は書かないでください。
- 内容を確かめ、必要なら公開を止めるか、直します。

2 節のものを見つけたとき:

- Issue に、ファイル名か、PR や Issue の番号だけを書いてください。中身と、中身への直接のリンクは書かないでください。
- PR に入っていたときは、取り込まずに閉じます。取り除いて、新しいブランチから出し直してください。同じブランチで消しても、前の commit に残るためです。
- Issue やコメントに入っていたときは、その部分か全体を、編集履歴も含めて消します。
- 取り込んだ後に見つかったときは、ファイルを消し、必要なら履歴を書き換えます。
- 閉じた PR、添付ファイルの URL、GitHub のキャッシュに残るものは、必要なら GitHub に削除を依頼します。応じるかどうかは GitHub が決めます。fork や手元の写しは、こちらでは消せません。

## 7. この文書について

- 所有者が PR で変えます。日本語版と英語版が食い違うときは、日本語版を優先します。

---

# Contributing

## 1. Getting started

- Issues and PRs may be in Japanese or English.
- Send small fixes such as typos directly as a PR. Discuss large changes in an issue first.
- Keep each PR to one purpose.
- Send PRs to `main`. Send changes that concern only the DP5 (XD-A4850) to `prototype/dp5`.
- Build notes are in [CODE.md](CODE.md) (Japanese). You may submit untested changes if you say so.
- Trying anything on a device is at your own judgment and risk. Recovery is not guaranteed.
- One person maintains this repository. Replies and merges are not guaranteed.

## 2. What not to include

Do not put any of the following, links to where they can be obtained, or code that fetches them, in issues, PRs, comments, attachments or commits.

- Device firmware, dumps, dictionaries, fonts, or images of the stock firmware's screens
- Disassembly, decompiler output, string lists or sizable byte sequences from them, including transcriptions by a person or an AI into another language, pseudocode or prose
- Authentication keys or procedures, or code or procedures that circumvent copy or usage restrictions
- Code or procedures that rewrite the internal storage or firmware, or install procedures (transferring the add-in and authentication)
- Off-device test environments or analysis scripts that use the device's software or dumps. You may state the name of the environment you used and the results
- Binaries built from this repository's code or that run on the device. We do not distribute the kernel; build it yourself
- Material under a confidentiality obligation, leaked material, or information taken from either

The following are fine.

- Code you wrote yourself, including tests that do not use the device's software or dumps, and scripts for general-purpose emulators
- Behavior and specifications learned by observation or analysis, described in your own words or tables. This includes the register values and order needed to operate the hardware
- Short constants for the model/firmware check, limited to the kinds and lengths already present
- Links to public repositories, documents or download pages, given as sources or development tools. Links that point directly to keys, procedures or anything listed above are not allowed

Remove anything that identifies a person or a unit, such as serial numbers, user names or location data, from photos, logs and screen captures.

If unsure, ask in an issue without pasting the material.

## 3. Basis and verification

- State in the PR what your code is based on: public documents, observation on a device or emulator, or static analysis.
- Keep hardware, emulator and static checks apart, and mark what you did not verify.
- When writing code based on disassembly, we recommend separating the reader from the writer. The reader describes only behavior and specifications; the writer works from that description. With AI, use separate sessions.
  - This is a recommendation for everyone, including the owner. It makes independent authorship easier to show; it does not guarantee the absence of rights issues.
  - Separate AI sessions have not been shown to have the same effect as separate people.

## 4. AI use

Contributions made with AI are welcome. Parts of this repository were generated by AI (Claude), and not every file has been read in full by a human ([CODE.md](CODE.md)). Some of the owner's PRs are written and posted by AI and reviewed only by AI; from now on, we state this in the PR.

For outside contributions:

- If AI produced a substantial part, state the tool and extent in the PR. Typo fixes and translation need no disclosure.
- A human must read all of it and be able to explain it before submission. The person who submits it is responsible.
- Do not let agents post issues, PRs or comments that a human has not reviewed.

## 5. License

- Contributions are provided under the license of the files they change. New files take the license of the directory they are placed in. [docs/english-summary.md](docs/english-summary.md) gives the scope and exceptions. Make sure you have the right to provide them.
- State the origin and license of third-party material in the PR. Do not copy material that has no license.
- Do not copy GPL code into MIT files (`loader/`, `include/`, `tools/`, the top-level `Makefile` and so on).

## 6. Contact and handling

Rights concerns:

- Open an [issue](https://github.com/kuroma6666/exword-dataplux/issues) stating the file and the right concerned. Issues are public, so do not include anything that cannot be made public.
- We check the report and, if needed, take the content down or correct it.

If you find something listed in section 2:

- Open an issue giving only the file name, or the PR or issue number. Do not include the material or a direct link to it.
- If it is in a PR, we close the PR without merging. Remove it and submit again from a new branch: deleting it on the same branch leaves it in earlier commits.
- If it is in an issue or comment, we delete that part or the whole post, including its edit history.
- If it is found after merging, we delete the file and, if needed, rewrite the history.
- For copies left in closed PRs, attachment URLs or GitHub's caches, we ask GitHub to remove them if needed. GitHub decides whether to do so. We cannot delete forks or local copies.

## 7. About this document

- The owner changes this document by PR. If the two versions differ, the Japanese version takes precedence.
