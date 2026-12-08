# SPDX-License-Identifier: MIT
# 最上位の入口。ローダ(ステージ 1・ステージ 2・ペイロード)と、Linux カーネルと kimg を作る。
#   make loader   ローダ 3 変種(dp10ldk、dp10ldg、dp10ldh の .d01)を $(O)/loader に作る
#   make kernel   Linux カーネル(linux/build.sh。初回は toolchain も作る)
#   make kimg     kimg($(O)/linux/out/dp10.kimg)を作る
#   make uboot    U-Boot(uboot/build.sh uboot)。$(O)/uboot/out-dp10/u-boot.bin を作る。toolchain が先に要る
#   make kimg-uboot  U-Boot + uImage の kimg($(O)/uboot/img/ub-dp10.kimg)を作る。kernel が先に済む
#   make all      loader と kimg(uboot と kimg-uboot は含めない)
#   make check-font  画面のフォントの表とフォントマップの SVG が、字形の絵と一致することを確かめる(make loader も確かめる)
#   make clean    $(O)/loader と、$(O)/uboot と、カーネルの成果物($(O)/linux/out)を消す(取得物と toolchain は残す)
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

toolchain:
	bash $(TOP)/linux/build.sh toolchain

kernel: toolchain
	bash $(TOP)/linux/build.sh kernel

kimg: kernel
	bash $(TOP)/linux/build.sh kimg

uboot: toolchain
	bash $(TOP)/uboot/build.sh uboot

kimg-uboot: kernel uboot
	bash $(TOP)/uboot/build.sh kimg

clean:
	rm -rf $(O)/loader $(LX)/out $(LX)/dp10 $(O)/uboot

distclean:
	rm -rf $(O)

.PHONY: all check-font loader toolchain kernel kimg uboot kimg-uboot clean distclean
