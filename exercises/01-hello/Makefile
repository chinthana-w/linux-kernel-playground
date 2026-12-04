# SPDX-License-Identifier: GPL-2.0
ifneq ($(KERNELRELEASE),)
obj-m += hello_kplay.o
ccflags-y += -I$(src)
else
include $(dir $(lastword $(MAKEFILE_LIST)))/../module-rules.mk
endif
