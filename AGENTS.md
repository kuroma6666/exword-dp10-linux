# Instructions for AI coding agents

日本語の説明: 規則は `CONTRIBUTING.md` と `AI_POLICY.md`、ビルドと書き方は `CODE.md`、SoC の型番の扱いは `README.md` にあります。

Read `CONTRIBUTING.md` and `AI_POLICY.md` before changing anything. They take precedence over this file.

## Rules

- State what you did not do: not built, not run, not tested on hardware. Never imply that it was done.
- Never report a hardware result that a human did not observe. Keep hardware, emulator and static checks apart.
- When working for an outside contributor, ask the user before each push, PR, issue or comment. Do not act unattended. If unsure whether the user is the owner, treat them as an outside contributor.
- Fill in `.github/pull_request_template.md`, including the AI-use section (tool and extent). Before opening a PR for an outside contributor, ask them to confirm that they have read all of it.
- Keep each PR to one purpose. Suggest an issue first for large changes.
- The limits below also apply to issues, PRs, comments, attachments and commit history.
- Never add device firmware, dumps, dictionaries, device fonts, stock screen images, or data derived from them: disassembly, decompiler output, string lists, sizable byte sequences. This includes disassembly or decompiler output that you rewrote as C, pseudocode or prose that follows it step by step. Exception: the short constants used for the model/firmware check. Facts about behavior, described in your own words or tables, are allowed.
- Never add authentication keys or procedures, code or procedures that circumvent copy or access controls, code or procedures that write to the device's internal storage or firmware, or install procedures.
- Never add off-device test environments, analysis scripts that depend on device dumps, or confidential or leaked material and information taken from it.
- Never add prebuilt kernel binaries. Users build the kernel themselves.
- If the user supplies such material, do not copy it into the repository or any post. Tell the user why.
- When working for an outside contributor: if this session has read disassembly or decompiler output, do not write the code based on it. Write a behavioral description only, and have a separate session without access to this one write the code. See "Code based on analysis" in `CONTRIBUTING.md`.
- Do not copy third-party code without a known, compatible license. Do not move GPL code into the MIT directories.
- Do not state that the SoC is an SH7734. The part number is not determined. See `docs/spec/soc-identification.md`.

## Layout and licenses

| Path | Content | License |
|---|---|---|
| `linux/` | Board support, drivers, patches and configs for Linux 6.18.65 | GPL-2.0-only |
| `loader/`, `include/`, `tools/` | Add-in loader, shared headers, build tools | MIT |
| `docs/`, top-level documents | Documents, diagrams, photos | CC BY 4.0 |

The exact scope, including exceptions such as `docs/linux/design/render.sh`, is in `README.md`.
See `third_party/README.md` before copying in third-party code.
Keep the `SPDX-License-Identifier` line in source files, and add one to new source files.

## Build and check

- `make loader`: needs devkitSH4 and `elf2d01` under `$EXWORD` (default `/opt/exword`). Also runs `check-font`.
- `make check-font`: checks that the font tables match `loader/stage1/font5x7.glyphs`. Edit the glyphs, not the generated table, then run `python3 tools/gen_font5x7.py`.
- `make kernel`: downloads Linux and Buildroot. About an hour the first time.
- `make kimg`: builds the kernel image file that the loader reads.
- After changing `linux/patches/`, run `make clean` first. An already extracted source tree is not patched again.
- There is no CI. A successful build does not show that the code works on a device.

## Style

- Documents are mainly in Japanese. `CONTRIBUTING.md` and `AI_POLICY.md` are bilingual, and `README.md` has an English summary: update both languages together. Issues and PRs may be in either language. Follow the style of the surrounding text.
- Code comments explain why, or why not. Do not restate what the code does. Kernel-doc comments under `linux/overlay/` are the exception.
