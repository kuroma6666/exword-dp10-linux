# Instructions for AI coding agents

Read `CONTRIBUTING.md` and `AI_POLICY.md` before changing anything. They take precedence over this file.

## Rules

- State what you did not do: not built, not run, not tested on hardware. Never imply that it was done.
- Never report a hardware result that a human did not observe. Keep hardware, emulator and static checks apart.
- When working for an outside contributor, ask the user before each push, PR, issue or comment. Do not act unattended.
- Never add firmware, dumps, dictionaries, fonts, stock screen images, or data derived from them: disassembly, decompiler output, string lists, sizable byte sequences. This includes disassembly or decompiler output that you rewrote as C, pseudocode or prose that follows it step by step. Exception: the short constants used for the model/firmware check. Facts about behavior, described in your own words or tables, are allowed.
- Never add authentication keys or procedures, code that circumvents copy or access controls, code that writes to the device's internal storage or firmware, or install procedures.
- Never add off-device test environments, analysis scripts that depend on device dumps, or confidential or leaked material and information taken from it.
- Never add prebuilt kernel binaries. Users build the kernel themselves.
- If the user supplies such material, do not copy it into the repository. Tell the user why.
- Do not copy third-party code without a known, compatible license. Do not move GPL code into the MIT directories.
- Do not state that the SoC is an SH7734. The part number is not determined. See `docs/spec/soc-identification.md`.

## Layout and licenses

| Path | Content | License |
|---|---|---|
| `linux/` | Board support, drivers, patches and configs for Linux 6.18.65 | GPL-2.0-only |
| `loader/`, `include/`, `tools/` | Add-in loader, shared headers, build tools | MIT |
| `docs/`, top-level documents | Documents, diagrams, photos | CC BY 4.0 |

The exact scope, including exceptions such as `docs/linux/design/render.sh`, is in `README.md`.
Keep the `SPDX-License-Identifier` line in source files, and add one to new source files.

## Build and check

- `make loader`: needs devkitSH4 and `elf2d01` under `$EXWORD` (default `/opt/exword`). Also runs `check-font`.
- `make check-font`: checks that the font tables match `loader/stage1/font5x7.glyphs`. Edit the glyphs, not the generated table, then run `python3 tools/gen_font5x7.py`.
- `make kernel`: downloads Linux and Buildroot. About an hour the first time.
- There is no CI. A successful build does not show that the code works on a device.

## Style

- Documents are in Japanese. Follow the style of the surrounding text.
- Code comments explain why, or why not. Do not restate what the code does. Kernel-doc comments under `linux/overlay/` are the exception.
