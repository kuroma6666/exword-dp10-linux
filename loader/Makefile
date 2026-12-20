# SPDX-License-Identifier: MIT
# ローダのビルド。既定は照合つきの dp10ldh だけ。照合なしの dp10ldk・dp10ldg は dev ターゲットでだけ作る。最上位の Makefile(make loader)から呼ぶ。SDK(devkitSH4、elf2d01)は、コンパイラとツールの場所としてだけ使う。
# 成果物は $(O)(既定 <最上位>/build/loader)に作る。SDK のフォルダには何も書かない。パスは空白を含まないこと。
.SUFFIXES:

TOP      ?= $(abspath $(dir $(lastword $(MAKEFILE_LIST)))/..)
EXWORD   ?= /opt/exword
PYTHON   ?= python3
O        ?= $(TOP)/build/loader
DEVKITPRO := $(EXWORD)/devkitPro
DEVKITSH4 := $(DEVKITPRO)/devkitSH4

CC       := $(DEVKITSH4)/bin/sh-elf-gcc
OBJCOPY  := $(DEVKITSH4)/bin/sh-elf-objcopy
ELF2D01  := $(DEVKITPRO)/tools/bin/elf2d01
ifeq ($(wildcard $(CC)),)
$(error sh-elf-gcc が見つからない: $(CC)  (EXWORD=<SDK のルート。既定 /opt/exword>。docs 参照))
endif

INC      := $(TOP)/include
S1       := $(TOP)/loader/stage1
S2       := $(TOP)/loader/stage2
PL       := $(TOP)/loader/payload
ARCH     := -mb -m4a-nofpu
CFLAGS_COMMON := $(ARCH) -std=gnu17 -O2 -Wall -Wextra -Wno-main -ffreestanding -fno-builtin -fno-tree-loop-distribute-patterns -I$(INC)
PCFLAGS  := $(CFLAGS_COMMON) -nostdlib
# 起動コードとリンカスクリプトは自前(loader_start.S、loader.ld)。SDK の crt0・ライブラリは使わない
LCFLAGS  := $(CFLAGS_COMMON)

# 変種(名前は d01 のモジュール名)。k: R4 の kimg から起動する。g: k に、RAM の検査と OS のファイル API による kimg の読み込みを足す。
# h: g に、機種・FW 版の照合を足す(-DLOADER_GATE)。dp10ldk と dp10ldg のバイト列は、照合の追加で変わらない。
# 詳細は CODE.md と docs/linux/linux-kernel-load.md
VARIANTS := dp10ldh
DEV_VARIANTS := dp10ldk dp10ldg

all: check-font $(addprefix $(O)/,$(addsuffix .d01,$(VARIANTS)))

# 照合なし変種。機種と FW 版を照合しないので、既定のビルドには入れない
dev: check-font
	@echo '警告: dp10ldk と dp10ldg は機種と FW 版を照合しません。開発用です。'
	$(MAKE) -f $(TOP)/loader/Makefile TOP=$(TOP) EXWORD=$(EXWORD) O=$(O) $(addprefix $(O)/,$(addsuffix .d01,$(DEV_VARIANTS)))

# 画面のフォントの表(font5x7.c)が、字形の絵(font5x7.glyphs)から作った表と一致することを確かめる
check-font:
	$(PYTHON) $(TOP)/tools/gen_font5x7.py --check

$(O)/stage.elf: $(S2)/stage.S $(S2)/stage.ld $(INC)/dp10/addrs.h
	@mkdir -p $(O)
	$(CC) $(ARCH) -nostdlib -x assembler-with-cpp -I$(INC) -Wl,-T,$(S2)/stage.ld -Wl,-Map,$@.map -o $@ $(S2)/stage.S
$(O)/stage.bin: $(O)/stage.elf
	$(OBJCOPY) -O binary $< $@

$(O)/payload_kboot.elf: $(PL)/start.S $(PL)/kboot.c $(PL)/payload.ld $(INC)/dp10/boot.h $(INC)/dp10/addrs.h
	@mkdir -p $(O)
	$(CC) $(PCFLAGS) -Wl,-T,$(PL)/payload.ld -Wl,-Map,$@.map -o $@ $(PL)/start.S $(PL)/kboot.c
$(O)/%.bin: $(O)/%.elf
	$(OBJCOPY) -O binary $< $@

LOADER_HEADERS := $(INC)/dp10/boot.h $(INC)/dp10/addrs.h $(S1)/arch.h $(S1)/mmio.h $(S1)/ldr_reason.h $(S1)/os_service.h
LOADER_SRC := $(S1)/loader.c $(S1)/loader_start.S $(S1)/arch.S $(S1)/payload_blob.S
LOADER_LD := $(S1)/loader.ld
KIMG_LOAD_SRC := $(S1)/arch_svc.S $(S1)/boot_console.c $(S1)/ram_check.c $(S1)/kimg_load.c $(S1)/font5x7.c
KIMG_LOAD_HEADERS := $(S1)/boot_console.h $(S1)/ram_check.h $(S1)/kimg_load.h $(INC)/dp10/font5x7.h
GATE_SRC := $(S1)/ldr_gate.c $(S1)/dp10_gate.c
GATE_HEADERS := $(S1)/ldr_gate.h $(INC)/dp10/gate.h
EMBED := -DSTAGE_BIN='"$(O)/stage.bin"' -DPAYLOAD_BIN='"$(O)/payload_kboot.bin"'

$(O)/dp10ldk.elf: $(LOADER_SRC) $(LOADER_LD) $(LOADER_HEADERS) $(O)/stage.bin $(O)/payload_kboot.bin
	@mkdir -p $(O)
	$(CC) $(LCFLAGS) -DLOADER_REFRESH -DLOADER_KERNEL $(EMBED) $(LOADER_SRC) -nostdlib -Wl,-T,$(LOADER_LD) -Wl,-Map,$@.map -o $@
$(O)/dp10ldk.d01: $(O)/dp10ldk.elf
	$(ELF2D01) -m dp10ldk $< $@

$(O)/dp10ldg.elf: $(LOADER_SRC) $(LOADER_LD) $(KIMG_LOAD_SRC) $(LOADER_HEADERS) $(KIMG_LOAD_HEADERS) $(O)/stage.bin $(O)/payload_kboot.bin
	@mkdir -p $(O)
	$(CC) $(LCFLAGS) -DLOADER_REFRESH -DLOADER_KERNEL -DLOADER_KIMG_LOAD $(EMBED) $(LOADER_SRC) $(KIMG_LOAD_SRC) -nostdlib -Wl,-T,$(LOADER_LD) -Wl,-Map,$@.map -o $@
$(O)/dp10ldg.d01: $(O)/dp10ldg.elf
	$(ELF2D01) -m dp10ldg $< $@

$(O)/dp10ldh.elf: $(LOADER_SRC) $(LOADER_LD) $(KIMG_LOAD_SRC) $(GATE_SRC) $(LOADER_HEADERS) $(KIMG_LOAD_HEADERS) $(GATE_HEADERS) $(O)/stage.bin $(O)/payload_kboot.bin
	@mkdir -p $(O)
	$(CC) $(LCFLAGS) -DLOADER_REFRESH -DLOADER_KERNEL -DLOADER_KIMG_LOAD -DLOADER_GATE $(EMBED) $(LOADER_SRC) $(KIMG_LOAD_SRC) $(GATE_SRC) -nostdlib -Wl,-T,$(LOADER_LD) -Wl,-Map,$@.map -o $@
$(O)/dp10ldh.d01: $(O)/dp10ldh.elf
	$(ELF2D01) -m dp10ldh $< $@

# 消す場所 $(1) がリポジトリかホームと同じ、またはそれを含む場所(/ も)なら、消さずに止める
define guard_rm
@p="$(abspath $(1))"; for k in "$(TOP)" "$(HOME)"; do case "$$k/" in "$${p%/}"/*) echo "消さずに止める: $$p は $$k を含む。専用のフォルダを指定してください" >&2; exit 1;; esac; done
endef

clean:
	$(call guard_rm,$(O))
	rm -rf -- "$(O)"

.PHONY: all clean check-font dev
