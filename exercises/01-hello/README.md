# 01 — Hello, module parameters, printk

## Objectives

- Build and load an out-of-tree module against a kernel tree.
- See why `MODULE_LICENSE("GPL")` is not a comment: it selects which exported symbols you may touch, and it is what the kernel's taint flags record.
- Pass data in through `module_param` and get data out through `printk` / `dmesg`.
- Return a real errno from `init` so `insmod` fails cleanly.

## Before you start

You already know C. The new constraints:

- There is no libc. `printk` is not `printf` (use `pr_info` / `pr_err`, which wrap it).
- `module_init` runs in process context, so it may sleep, but it must return promptly. A failure returns a negative errno (`-EINVAL`), and the kernel then does not call your exit function.
- A `charp` parameter aliases the kernel's copy of the argument. Do not write through it. That is why this one is mode `0444`.

`MODULE_LICENSE("GPL")` is the string the loader recognizes. The SPDX line on the file is `GPL-2.0`, which matches the kernel. A module tagged `Proprietary` loads only if it avoids GPL-only symbols, and it taints the kernel. Use `GPL` here.

## Tasks

The parameter block and the `module_init` / `module_exit` wiring are already in `hello_kplay.c`. Fill in the two `TODO(you)` sections.

1. On init, reject `repeat` outside `1..10` with `pr_err("kplay: repeat out of range\n")` and `return -EINVAL`.
2. Otherwise print `kplay: hello, <greeting>` with `pr_info`, exactly `repeat` times, one kernel message each.
3. On exit, print `kplay: goodbye` with `pr_info`.
4. Remove the placeholder messages. The test looks for the exact strings above.

## Build and run

Against the playground kernel (after `make kernel` at the repo root):

```sh
make -C exercises/01-hello
```

`KDIR` is selected by `scripts/find-kdir.sh`: the tree recorded in `build/kdir` if you have built the guest, otherwise the running kernel's headers. A `.ko` built against headers that are not that kernel will not `insmod` (vermagic). Rebuild after `make kernel`.

Host kernel (can panic the machine you are sitting at; the stubs are safe, your later edits might not be):

```sh
sudo sh exercises/01-hello/test.sh
```

Guest, which is the setup to use once `make qemu` works:

```sh
make test-vm EX=01-hello
```

Or from the guest shell: `insmod /mnt/host/exercises/01-hello/hello_kplay.ko greeting=kernel repeat=2` then `dmesg | tail` and `rmmod hello_kplay`.

## Acceptance

`test.sh` passes when all of these are true:

- `insmod hello_kplay.ko greeting=NAME repeat=2` produces exactly two `kplay: hello, NAME` lines.
- `rmmod hello_kplay` produces `kplay: goodbye`.
- `insmod hello_kplay.ko repeat=0` and `repeat=11` both fail, and dmesg contains `kplay: repeat out of range`.

The script fails on the unmodified skeleton. That is the starting point, not a broken repo.

## Hints

- `pr_info("kplay: hello, %s\n", greeting);`
- A `for` loop is enough. Do not invent a workqueue.
- After a failed `insmod`, `lsmod` must not show the module. If it does, you returned 0 from the error path.
- `dmesg -w` in another terminal is the fastest feedback while you edit. On the 9p share you can `rmmod`, rebuild on the host, `insmod` again without rebooting.

## Read

- [Printk basics](https://docs.kernel.org/core-api/printk-basics.html)
- [Message logging](https://docs.kernel.org/core-api/printk-basics.html) and the level prefixes (`pr_err` is `KERN_ERR`, `pr_info` is `KERN_INFO`)
- Kernel tree: `Documentation/core-api/printk-basics.rst`, `include/linux/moduleparam.h`
- LDD3 chapter 2 is the right shape and the wrong details. It predates `pr_info`, `module_param`'s current permissions model, and the removal of `MODULE_PARM`. Trust the header and `docs.kernel.org` when they disagree with the book. See also the [LDD3 caveats](https://lwn.net/Kernel/LDD3/) collected on LWN.
