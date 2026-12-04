# Linux kernel development playground

A course-in-a-repo for an engineer who is comfortable in C and new to the kernel. You write the code. The repository gives you a guest kernel, a QEMU boot, eight out-of-tree modules with the boring lifecycle already wired, and tests that fail until the `TODO(you)` sections do what they say.

There is no solutions directory. Pasting in a finished module skips the only part that teaches anything.

## What you will be able to do

Load a module you built, expose a device and a sysfs file, share state across a thread and a timer without corrupting it, copy bytes to and from userspace without oopsing, and read an oops well enough to say which function faulted. The last exercise is a small virtual device, then the mechanics of sending a real patch to a maintainer. The patch you send, if you send one, is a fix to existing kernel code, not one of these lab modules.

## Prerequisites

- C: pointers, structs, headers, the difference between an integer error and a crash.
- A Linux host. The commands below are for Ubuntu 24.04. Another distribution needs the same tools (gcc, make, flex, bison, bc, qemu, a static busybox, libssl, libelf).
- No prior kernel work. You do not need to know what a kobject is yet.

```sh
sudo apt-get install -y build-essential flex bison bc libssl-dev libelf-dev \
  libncurses-dev qemu-system-x86 busybox-static cpio gzip xz-utils curl \
  ca-certificates git python3 perl kmod gdb musl-tools
./scripts/dev-env-check.sh
```

`musl-tools` is only for the static ioctl tests that run inside the initramfs. `linux-headers-$(uname -r)` (or `linux-headers-generic`) lets you compile before the guest kernel exists. A module built against those headers will not load in the guest.

## Learning path

| | Exercise | You add |
| --- | --- | --- |
| 01 | [Hello, parameters, printk](exercises/01-hello/README.md) | `init`/`exit` behavior, `module_param`, log levels |
| 02 | [Character device](exercises/02-chardev/README.md) | `read`/`write`/`ioctl`, `copy_to_user` |
| 03 | [procfs and sysfs](exercises/03-proc-sysfs/README.md) | `seq_file`, kobject attributes |
| 04 | [Threads, workqueues, timers](exercises/04-threads/README.md) | Where you may sleep |
| 05 | [Locking and RCU](exercises/05-locking/README.md) | A race, a mutex, an atomic, an RCU list |
| 06 | [Memory](exercises/06-memory/README.md) | `kmalloc` / `vmalloc` / slab, user pointers |
| 07 | [Debugging](exercises/07-debugging/README.md) | dynamic debug, ftrace, KASAN, lockdep, oops, gdb |
| 08 | [Capstone and a first patch](exercises/08-capstone/README.md) | A virtual sensor, then `checkpatch` and `format-patch` |

Do them in order. Later labs use the earlier ones without re-teaching them. [docs/cheat-sheet.md](docs/cheat-sheet.md) is the page to keep open. [docs/SKILLS.md](docs/SKILLS.md) is what you can put on a resume after a lab's test passes, and not before.

## Progress

Tick these yourself. The tests are the evidence.

- [ ] Packages installed (`./scripts/dev-env-check.sh`)
- [ ] `make check-skeleton` builds every module against some kernel headers
- [ ] `make kernel` produced a guest bzImage (`build/kernelrelease` exists)
- [ ] `make rootfs` produced `build/initramfs.cpio.gz`
- [ ] `make qemu` reaches a shell and `/mnt/host` is this repository
- [ ] 01 hello: `make test-vm EX=01-hello` prints `PASS`
- [ ] 02 character device
- [ ] 03 procfs and sysfs
- [ ] 04 threads, workqueue, timer
- [ ] 05 locking and RCU, including one run of the racy mode by hand
- [ ] 06 memory and `copy_from_user`
- [ ] 07 dynamic debug passes, and `exercises/07-debugging/NOTES.md` answers the oops, ftrace, and (if you built it) KASAN or lockdep questions
- [ ] 08 capstone test passes
- [ ] 08 upstream drill: a local `git format-patch` you have read yourself, not mailed

## Build and test

`make` with no target prints this list. It does not start a kernel build.

```sh
make check-skeleton          # compile every lab. This is the green CI job.
make kernel                   # download the pinned LTS and build bzImage
make rootfs                   # busybox initramfs (alias: make initramfs)
make qemu                     # boot. The repo is mounted at /mnt/host
```

The kernel version pin is `kernel/VERSION` (currently the 6.18 LTS). Override it with `KERNEL_VERSION=x.y.z make kernel` after you have a reason to. The first build configures a small guest (tinyconfig, plus the in-tree KVM guest fragment, plus `kernel/guest.fragment`) and compiles `bzImage`. Later builds are incremental unless you pass `KPLAY_REBUILD=1`.

Edit loop, once the guest is up:

```sh
# terminal 1
make qemu

# terminal 2
make -C exercises/01-hello
```

Inside the guest:

```sh
insmod /mnt/host/exercises/01-hello/hello_kplay.ko greeting=kernel repeat=2
dmesg | tail
rmmod hello_kplay
sh /mnt/host/exercises/01-hello/test.sh
```

Leave the guest with `poweroff -f`, or Ctrl-a then x.

Run one lab's test from the host, in a throwaway VM:

```sh
make test-vm EX=01-hello
```

That rebuilds the module against `build/kdir`, boots, runs `test.sh`, and exits. Until you finish the TODOs the guest status is failure. That is the assignment, not a broken checkout.

`make test-host` loads the modules into the kernel you are running. Prefer QEMU. A bug in your edit can panic the machine the test runs on. Continuous integration does this on a disposable runner and marks the job as allowed to fail; see below.

### Which kernel are you building against?

`scripts/find-kdir.sh` picks, in order:

1. `build/kdir`, written by `make kernel` (the guest you boot)
2. `/lib/modules/$(uname -r)/build`, if that directory exists
3. the newest `/usr/src/linux-headers-*-generic`

A `.ko` remembers the version string of the tree it was built against. `insmod` into a different kernel fails with a vermagic error. After `make kernel`, run `make -C exercises/01-hello clean` once if you had previously compiled against the host headers.

More on KASAN, lockdep, gdb, and Docker: [docs/dev-environment.md](docs/dev-environment.md).

## How a lab is laid out

Each directory under `exercises/` has:

- a `Makefile` that is the out-of-tree Kbuild entry (`obj-m`)
- a `.c` file whose `module_init`, registration, and `module_exit` are already correct
- `TODO(you)` comments that name the exact strings, return values, and locking the test checks
- `test.sh`, which fails on the skeleton
- a `README.md` with the objective, the task, the acceptance criteria, hints, and the docs to read

Userspace programs named `test_user.c` are the acceptance harness for ioctl. They are not a reference driver.

`MODULE_LICENSE("GPL")` is required in every module. That string is what the loader uses to decide whether you may call GPL-only exports. The SPDX line on each file is `GPL-2.0`, which is the kernel's license. This repository uses the same license; see `LICENSE`.

## Continuous integration

[`.github/workflows/ci.yml`](.github/workflows/ci.yml) has three jobs:

| Job | Expected result |
| --- | --- |
| `skeleton` | Green. Compiles every module and the userspace tests against the runner's kernel headers. |
| `checkpatch` | Informational (`continue-on-error`). Style nits, including ones inside unfinished TODOs. |
| `acceptance` | Red until you implement the TODOs. It loads the modules and runs `test.sh`. It does not fail the workflow. |

Do not "fix" CI by weakening a test. Finish the TODO.

## Layout

```
Makefile                  front door
kernel/VERSION            pinned LTS
kernel/guest.fragment     guest config on top of tinyconfig
kernel/kasan.fragment     optional
kernel/lockdep.fragment   optional
kernel/kcsan.fragment     optional
kernel/initramfs/init     pid 1
scripts/                  download, build, boot, test
exercises/                the eight labs
docs/cheat-sheet.md
docs/SKILLS.md
docs/dev-environment.md
docs/upstream-first-patch.md
docs/samples/oops-lab.txt
docker/Dockerfile
.devcontainer/
```

`build/` is gitignored. It holds the tarball, the kernel object tree, and the initramfs.

## First thing to do

Install the packages, run `./scripts/dev-env-check.sh`, then `make check-skeleton` so you know the toolchain works. Then `make kernel` and `make rootfs` before you expect `insmod` to succeed. Read `exercises/01-hello/README.md` and write the two TODOs yourself.
