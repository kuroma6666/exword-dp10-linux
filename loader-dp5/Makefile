# SPDX-License-Identifier: MIT
# DP5(XD-A4850)のローダ dp5ld のビルド。最上位の Makefile(make loader-dp5)から呼ぶ。SDK(devkitSH4、elf2d01)は、コンパイラとツールの場所としてだけ使う。
# 成果物は $(O)(既定 <最上位>/build/loader-dp5)に作る。SDK のフォルダには何も書かない。パスは空白を含まないこと。
# 起動コード(loader/stage1/loader_start.S)とリンカスクリプト(loader/stage1/loader.ld)、画面のフォント(loader/stage1/font5x7.c)は、DP10 のローダと共用する。SDK の crt0 は使わない。
#   make all    dp5ld.d01 を作る(書込み監査・ホスト試験は make check)
#   make check  ホスト試験(tests/)と、書込み監査(scripts/audit_writes.py)、パッケージの htm の改行検査
#   make pkg-htm  パッケージの htm 3 本を $(O)/pkg に CRLF で作る(LF では OS がアドインを起動しない)
.SUFFIXES:

TOP      ?= $(abspath $(dir $(lastword $(MAKEFILE_LIST)))/..)
EXWORD   ?= /opt/exword
PYTHON   ?= python3
O        ?= $(TOP)/build/loader-dp5
DEVKITPRO := $(EXWORD)/devkitPro
DEVKITSH4 := $(DEVKITPRO)/devkitSH4

CC       := $(DEVKITSH4)/bin/sh-elf-gcc
OBJCOPY  := $(DEVKITSH4)/bin/sh-elf-objcopy
OBJDUMP  := $(DEVKITSH4)/bin/sh-elf-objdump
NM       := $(DEVKITSH4)/bin/sh-elf-nm
ELF2D01  := $(DEVKITPRO)/tools/bin/elf2d01
ifeq ($(wildcard $(CC)),)
$(error sh-elf-gcc が見つからない: $(CC)  (EXWORD=<SDK のルート。既定 /opt/exword>。docs 参照))
endif

D5       := $(TOP)/loader-dp5
S1       := $(TOP)/loader/stage1
INC      := $(TOP)/include
ARCH     := -mb -m4a-nofpu
CFLAGS   := $(ARCH) -std=gnu17 -O2 -Wall -Wextra -Wno-main -ffreestanding -fno-builtin -fno-tree-loop-distribute-patterns -I$(INC) -I$(D5)/src

all: $(O)/dp5ld.d01 $(O)/dp5ld.dis $(O)/stub.dis

# stub(位置独立。OS を止めた後に動く)。フラットバイナリにして、ローダに埋め込む
$(O)/stub.elf: $(D5)/src/stub.S $(D5)/src/stub.ld
	@mkdir -p $(O)
	$(CC) $(ARCH) -nostdlib -x assembler-with-cpp -Wl,-T,$(D5)/src/stub.ld -Wl,-Map,$@.map -o $@ $(D5)/src/stub.S
$(O)/stub.bin: $(O)/stub.elf
	$(OBJCOPY) -O binary $< $@
$(O)/stub.dis: $(O)/stub.elf
	$(OBJDUMP) -d -z $< > $@

DP5_SRC := $(D5)/src/dp5ld.c $(D5)/src/arch.S $(D5)/src/stub_blob.S $(S1)/loader_start.S $(S1)/font5x7.c
DP5_HDR := $(D5)/src/dp5_gate.h $(D5)/src/dp5_plan.h $(D5)/src/dp5_screen.h $(INC)/dp10/font5x7.h $(INC)/dp10/boot.h

$(O)/dp5ld.elf: $(DP5_SRC) $(DP5_HDR) $(S1)/loader.ld $(O)/stub.bin
	@mkdir -p $(O)
	$(CC) $(CFLAGS) -DSTUB_BIN='"$(O)/stub.bin"' $(DP5_SRC) -nostdlib -Wl,-T,$(S1)/loader.ld -Wl,-Map,$@.map -o $@
$(O)/dp5ld.d01: $(O)/dp5ld.elf
	$(ELF2D01) -m dp5ld $< $@
$(O)/dp5ld.dis: $(O)/dp5ld.elf
	$(OBJDUMP) -d -z $< > $@
	$(NM) -S -n $< > $(O)/dp5ld.nm

pkg-htm:
	$(PYTHON) -I -X utf8 $(D5)/scripts/mkpkg_htm.py write $(O)/pkg

check: all pkg-htm
	bash $(D5)/scripts/run_host_test.sh
	$(PYTHON) -I -X utf8 $(D5)/scripts/audit_writes.py $(O)
	$(PYTHON) -I -X utf8 $(D5)/scripts/mkpkg_htm.py check $(O)/pkg

clean:
	rm -rf $(O)

.PHONY: all check clean pkg-htm
