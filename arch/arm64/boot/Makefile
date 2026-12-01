#
# arch/arm64/boot/Makefile
#
# This file is included by the global makefile so that you can add your own
# architecture-specific flags and dependencies.
#
# This file is subject to the terms and conditions of the GNU General Public
# License.  See the file "COPYING" in the main directory of this archive
# for more details.
#
# Copyright (C) 2012, ARM Ltd.
# Author: Will Deacon <will.deacon@arm.com>
#
# Based on the ia64 boot/Makefile.
#

include $(srctree)/arch/arm64/boot/dts/qcom/Makefile

targets := Image Image.gz

DTB_NAMES := $(subst $\",,$(CONFIG_BUILD_ARM64_APPENDED_DTB_IMAGE_NAMES))
ifneq ($(DTB_NAMES),)
DTB_LIST := $(addsuffix .dtb,$(DTB_NAMES))
DTB_OBJS := $(addprefix $(obj)/dts/,$(DTB_LIST))
else
DTB_OBJS := $(shell find $(obj)/dts/ -name \*.dtb)
endif

$(obj)/Image: vmlinux FORCE
	$(call if_changed,objcopy)

$(obj)/Image.gz: $(obj)/Image FORCE
	$(call if_changed,gzip)

# G0335D: the DTBs compiled from dts/qcom carry no
# qcom,mdss_dsi_ft8716_8080p_video node, so the kernel falls back to the dual
# Sharp 2560x1600 panel and the display comes up garbled (DSI BTA errors).
# Use the stock 7.1.2 DTB taken from the device boot.img instead.
G0335D_STOCK_DTB := $(srctree)/extracted/stock_7.1.2_msm8996pro-v1.1-pmi8996-mtp.dtb
ifneq ($(wildcard $(G0335D_STOCK_DTB)),)
$(obj)/Image.gz-dtb: $(obj)/Image.gz $(G0335D_STOCK_DTB) FORCE
else
$(obj)/Image.gz-dtb: $(obj)/Image.gz $(DTB_OBJS) FORCE
endif
	$(call if_changed,cat)

install: $(obj)/Image
	$(CONFIG_SHELL) $(srctree)/$(src)/install.sh $(KERNELRELEASE) \
	$(obj)/Image System.map "$(INSTALL_PATH)"

zinstall: $(obj)/Image.gz
	$(CONFIG_SHELL) $(srctree)/$(src)/install.sh $(KERNELRELEASE) \
	$(obj)/Image.gz System.map "$(INSTALL_PATH)"
