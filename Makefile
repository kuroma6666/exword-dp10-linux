# SPDX-License-Identifier: MIT
# 最上位の入口。ローダ(ステージ 1・ステージ 2・ペイロード)と、Linux カーネルと kimg を作る。
#   make loader   ローダ 3 変種(dp10ldk、dp10ldg、dp10ldh の .d01)を $(O)/loader に作る
#   make kernel   Linux カーネル(linux/build.sh。初回は toolchain も作る)
#   make kimg     kimg($(O)/linux/out/dp10.kimg)を作る
#   make all      loader と kimg
#   make loader-dp5  DP5(XD-A4850)のローダ dp5ld の .d01 を $(O)/loader-dp5 に作る(make check-dp5 でホスト試験と書込み監査)
#   make kernel-dp5  DP5 用の Linux カーネル(linux/build.sh の BOARD=dp5。zImage は $(LX)/out-dp5/zImage)
#   make check-font  画面のフォントの表とフォントマップの SVG が、字形の絵と一致することを確かめる(make loader も確かめる)
#   make clean    $(O)/loader と、カーネルの成果物($(O)/linux/out)を消す(取得物と toolchain は残す)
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
export EXWORD O LX

all: loader kimg

check-font:
	python3 $(TOP)/tools/gen_font5x7.py --check

loader:
	$(MAKE) -f $(TOP)/loader/Makefile TOP=$(TOP) EXWORD=$(EXWORD) O=$(O)/loader

loader-dp5:
	$(MAKE) -f $(TOP)/loader-dp5/Makefile TOP=$(TOP) EXWORD=$(EXWORD) O=$(O)/loader-dp5

check-dp5:
	$(MAKE) -f $(TOP)/loader-dp5/Makefile TOP=$(TOP) EXWORD=$(EXWORD) O=$(O)/loader-dp5 check

toolchain:
	bash $(TOP)/linux/build.sh toolchain

kernel: toolchain
	bash $(TOP)/linux/build.sh kernel

kimg: kernel
	bash $(TOP)/linux/build.sh kimg

kernel-dp5: toolchain
	BOARD=dp5 bash $(TOP)/linux/build.sh kernel

clean:
	rm -rf $(O)/loader $(O)/loader-dp5 $(LX)/out $(LX)/dp10 $(LX)/out-dp5 $(LX)/dp5 $(LX)/busybox-dp5

distclean:
	rm -rf $(O)

.PHONY: all check-font loader loader-dp5 check-dp5 toolchain kernel kernel-dp5 kimg clean distclean
