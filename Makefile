# SPDX-License-Identifier: MIT
# 最上位の入口。ローダ(ステージ 1・ステージ 2・ペイロード)と、Linux カーネルと kimg を作る。
#   make loader   照合つきローダ(dp10ldh の .d01)だけを $(O)/loader に作る
#   make loader-dev  照合なしローダ(dp10ldk、dp10ldg の .d01)を $(O)/loader に作る(開発用。機種と FW 版を照合しない)
#   make kernel   Linux カーネル(linux/build.sh。初回は toolchain も作る)
#   make kimg     kimg($(O)/linux/out/dp10.kimg)を作る
#   make all      loader と kimg
#   make check-font  画面のフォントの表とフォントマップの SVG が、字形の絵と一致することを確かめる(make loader も確かめる)
#   make check-kimg-header  ローダの kimg のヘッダの検査を、ホストの gcc(HOSTCC)で試験する(SDK は要らない)
#   make clean    $(O)/loader と、カーネルの成果物($(LX)/out)と、展開済みのカーネルソース($(LX)/dp10)を消す(取得物と toolchain は残す)
#   make distclean  $(O) 全体を消す(toolchain の再作成に 1 時間前後かかる)
# 変数:
#   EXWORD  SDK(devkitSH4、elf2d01)のルート。既定 /opt/exword。コンパイラとツールの場所としてだけ使い、何も書かない
#   O       成果物と作業物の出力先。既定 <リポジトリの最上位>/build
#   LX      Linux・Buildroot の取得物と toolchain の置き場。既定 $(O)/linux(既存のものを使い回すときに指定する)
# パスは空白を含まないこと。
.SUFFIXES:

TOP := $(abspath $(dir $(lastword $(MAKEFILE_LIST))))
EXWORD ?= /opt/exword
O ?= $(TOP)/build
LX ?= $(O)/linux
HOSTCC ?= gcc
export EXWORD O LX

all: loader kimg

check-font:
	python3 $(TOP)/tools/gen_font5x7.py --check

check-kimg-header:
	@mkdir -p $(O)/host
	$(HOSTCC) -std=gnu17 -Wall -Wextra -Werror -I$(TOP)/include $(TOP)/loader/stage1/kimg_header_test.c -o $(O)/host/kimg_header_test
	$(O)/host/kimg_header_test

loader:
	$(MAKE) -f $(TOP)/loader/Makefile TOP=$(TOP) EXWORD=$(EXWORD) O=$(O)/loader

loader-dev:
	$(MAKE) -f $(TOP)/loader/Makefile TOP=$(TOP) EXWORD=$(EXWORD) O=$(O)/loader dev

toolchain:
	bash $(TOP)/linux/build.sh toolchain

kernel: toolchain
	bash $(TOP)/linux/build.sh kernel

kimg: kernel
	bash $(TOP)/linux/build.sh kimg

# 消す場所 $(1) がリポジトリかホームと同じ、またはそれを含む場所(/ も)なら、消さずに止める
define guard_rm
@p="$(abspath $(1))"; for k in "$(TOP)" "$(HOME)"; do case "$$k/" in "$${p%/}"/*) echo "消さずに止める: $$p は $$k を含む。専用のフォルダを指定してください" >&2; exit 1;; esac; done
endef

clean:
	$(call guard_rm,$(O))
	$(call guard_rm,$(LX))
	rm -rf -- "$(O)/loader" "$(LX)/out" "$(LX)/dp10"

distclean:
	$(call guard_rm,$(O))
	rm -rf -- "$(O)"

.PHONY: all check-font check-kimg-header loader loader-dev toolchain kernel kimg clean distclean
