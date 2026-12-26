# Instructions for AI coding agents

日本語の説明: 規則は `CONTRIBUTING.md`、ビルドと書き方は `CODE.md` にあります。

Read `CONTRIBUTING.md` first. It takes precedence over this file. Its limits apply to files, commits, issues, PRs and comments.

- State what you did not do: not built, not run, not tested on hardware. Never report a hardware result that a human did not observe.
- When working for an outside contributor, make sure a human has reviewed every issue, PR or comment before it is posted. When working for the owner, state in the PR that AI wrote it and, after review, in the PR body or a comment whether only AI reviewed it. If unsure whose work it is, treat it as an outside contribution.
- Fill in the PR template, including the AI-use field.
- If the user supplies material listed in section 2 of `CONTRIBUTING.md`, do not copy it into the repository or any post. Tell the user why.
- If this session has read disassembly, prefer writing a behavioral description and leaving the code to a separate session.
- Do not state that the SoC is an SH7734. The part number is not determined. See `docs/spec/soc-identification.md`.
- Keep `SPDX-License-Identifier` lines, and add one to new source files. Licenses by directory are in `docs/licensing.md` (Japanese) and `docs/english-summary.md`. Read `third_party/README.md` before copying in third-party code.
- `make loader` builds only the verifying loader `dp10ldh` and checks the font tables. The non-verifying variants `dp10ldk` and `dp10ldg` are built only by `make loader-dev`; they do not verify the model or firmware version. To change the font, edit `loader/stage1/font5x7.glyphs`, then run `python3 tools/gen_font5x7.py`.
- `make kimg` builds the kernel image that the loader reads. The build records the SHA-256 of the kernel version, tarball and `linux/patches/` used for the extracted source tree, and stops with a `make clean` notice if they differ or if the tree has no record (for example after a patch failed to apply); it never deletes the tree itself. `linux/overlay/` is synced on every build, so changes and additions do not stop the build; only a file removed from the overlay stops it, because the old copy would stay in the extracted tree. It also stops if a line of `linux/configs/dp10.fragment` does not survive into the final `.config`.
- CI (`.github/workflows/check.yml`) has two jobs. `check` runs the checks that need no SDK: `make check-font` and `make check-kimg-header`. `kernel` builds the Buildroot toolchain with `bash linux/build.sh toolchain` (skipped when the GitHub Actions cache hits) and the kernel with `bash linux/build.sh kernel`, once with the default config and once more with the experimental options listed in the workflow (`DP10_KEY_IRQ`, `SH_DP10_USB_ETH`, `SH_DP10_SDHI`, `SH_DP10_TOUCH`) enabled, for each one that `linux/configs/dp10.fragment` lists as `# CONFIG_... is not set`. The second build is skipped when none is listed. A new opt-in option must be added to the workflow to be built. CI does not build the loader and does not test on hardware. A successful build does not show that the code works on a device.
- Update the Japanese and English parts of `CONTRIBUTING.md` and `README.md` together. When the Japanese pages under `docs/` (`current.md`, `scope.md`, `licensing.md`) change, update `docs/english-summary.md` as well.
