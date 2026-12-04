# SPDX-License-Identifier: GPL-2.0
# Host-side rules for an out-of-tree module. Included only when the exercise
# Makefile is invoked directly (not when Kbuild is reading it).

REPO := $(abspath $(dir $(lastword $(MAKEFILE_LIST)))/..)
KDIR ?= $(shell $(REPO)/scripts/find-kdir.sh)

ifeq ($(strip $(KDIR)),)
$(error No kernel headers. Run scripts/dev-env-check.sh or make kernel)
endif

.PHONY: all clean
all:
	$(MAKE) -C $(KDIR) M=$(CURDIR) modules

clean:
	$(MAKE) -C $(KDIR) M=$(CURDIR) clean
