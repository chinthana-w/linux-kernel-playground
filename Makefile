# SPDX-License-Identifier: GPL-2.0
# Front door for the kernel playground. `make` prints help on purpose so a
# fresh clone does not start a kernel build.

ROOT := $(abspath $(dir $(lastword $(MAKEFILE_LIST))))
EXERCISES := \
	01-hello \
	02-chardev \
	03-proc-sysfs \
	04-threads \
	05-locking \
	06-memory \
	07-debugging \
	08-capstone

.PHONY: help all check-skeleton test-helpers test-helpers-static \
	test-host test-vm kernel rootfs initramfs qemu qemu-gdb \
	checkpatch env modules clean

.DEFAULT_GOAL := help

help:
	@echo "Linux kernel development playground"
	@echo
	@echo "  make env               Check host packages"
	@echo "  make check-skeleton    Compile every exercise (this stays green)"
	@echo "  make modules           Same as check-skeleton"
	@echo "  make kernel            Download and build the pinned LTS guest kernel"
	@echo "  make rootfs            Build the busybox initramfs (alias: initramfs)"
	@echo "  make qemu              Boot the guest. Repo is at /mnt/host"
	@echo "  make qemu-gdb          Boot paused for gdb on tcp:1234"
	@echo "  make test-vm EX=01-hello"
	@echo "                         Build that exercise and run its test in QEMU"
	@echo "  make test-host         Load modules into THIS kernel (can panic it)"
	@echo "  make checkpatch        Informational style check"
	@echo "  make clean             Remove module build products"
	@echo
	@echo "Exercises:"
	@printf '  %s\n' $(EXERCISES)
	@echo
	@echo "Acceptance tests fail until you finish the TODO(you) sections."
	@echo "See README.md."

all: check-skeleton

env:
	$(ROOT)/scripts/dev-env-check.sh

check-skeleton modules:
	@set -eu; for e in $(EXERCISES); do \
		echo "==> $$e"; \
		$(MAKE) -C $(ROOT)/exercises/$$e; \
	done
	$(MAKE) test-helpers

test-helpers:
	$(MAKE) -C $(ROOT)/exercises/02-chardev test_user
	$(MAKE) -C $(ROOT)/exercises/06-memory test_user
	$(MAKE) -C $(ROOT)/exercises/08-capstone test_user

test-helpers-static:
	$(MAKE) -C $(ROOT)/exercises/02-chardev test_user.static
	$(MAKE) -C $(ROOT)/exercises/06-memory test_user.static
	$(MAKE) -C $(ROOT)/exercises/08-capstone test_user.static

kernel:
	$(ROOT)/scripts/build-kernel.sh

rootfs initramfs:
	$(ROOT)/scripts/build-rootfs.sh

qemu:
	$(ROOT)/scripts/run-qemu.sh

qemu-gdb:
	KPLAY_GDB=1 $(ROOT)/scripts/run-qemu.sh

test-vm:
	@if [ -z "$(EX)" ]; then \
		echo "usage: make test-vm EX=01-hello"; \
		exit 1; \
	fi
	$(ROOT)/scripts/test-in-vm.sh $(EX)

test-host:
	@echo "Loading modules into the running kernel. Prefer 'make test-vm'."
	$(ROOT)/scripts/test-host.sh

checkpatch:
	$(ROOT)/scripts/run-checkpatch.sh

clean:
	@set -eu; for e in $(EXERCISES); do \
		$(MAKE) -C $(ROOT)/exercises/$$e clean || true; \
		rm -f $(ROOT)/exercises/$$e/test_user $(ROOT)/exercises/$$e/test_user.static; \
	done
