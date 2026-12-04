# SPDX-License-Identifier: GPL-2.0
ifneq ($(KERNELRELEASE),)
obj-m += vtemp_kplay.o
ccflags-y += -I$(src)
else
include $(dir $(lastword $(MAKEFILE_LIST)))/../module-rules.mk

test_user: test_user.c kplay_vtemp.h
	$(CC) -O2 -std=c11 -Wall -Wextra -Werror -o $@ test_user.c

test_user.static: test_user.c kplay_vtemp.h
	musl-gcc -static -O2 -std=c11 -Wall -Wextra -Werror -o $@ test_user.c
endif
