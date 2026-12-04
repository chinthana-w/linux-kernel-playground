# Development environment

Ubuntu 24.04 is the reference host. The packages are listed in the top-level README and in `scripts/dev-env-check.sh`.

## Two kernels, on purpose

You compile modules against a kernel build tree (`KDIR`). You load them into a running kernel. Those must be the same tree.

| Tree | How you get it | Load it where |
| --- | --- | --- |
| Distro headers | `linux-headers-$(uname -r)` or `linux-headers-generic` | the host kernel, if the versions match |
| Playground guest | `make kernel` writes `build/kdir` | only the QEMU guest from `make qemu` |

`make check-skeleton` is happy with distro headers. `insmod` of that `.ko` inside the guest fails. After the guest exists, `make clean` in the exercise directory and build again so `find-kdir.sh` picks `build/kdir`.

`MODULE_SIG` and `MODVERSIONS` are off in `kernel/guest.fragment` so an out-of-tree module loads without a signature and without a full `make modules` just to produce symbol CRCs. Do not copy that choice into a distro kernel config. It is a lab shortcut.

## What `make kernel` does

1. Downloads `linux-$(cat kernel/VERSION).tar.xz` from cdn.kernel.org and checks the sha256 against `sha256sums.asc`.
2. Configures `KPLAY_BASE` (default `tinyconfig`), merges `kernel/configs/kvm_guest.config` when that file exists, then merges `kernel/guest.fragment`. tinyconfig is 32-bit unless told otherwise; the fragment forces `CONFIG_64BIT` so the guest matches the x86_64 busybox.
3. Refuses to build if 9p, the serial console, modules, proc/sysfs essentials, or initrd support did not survive `olddefconfig`. If that happens, retry with `KPLAY_BASE=defconfig`. The build is larger and the guest is less likely to be missing a dependency.
4. Builds `bzImage` and runs `modules_prepare`. The image is `build/kbuild/arch/x86/boot/bzImage`.

`KPLAY_REBUILD=1` reconfigures. `KPLAY_JOBS` overrides the job count. `ccache` is used when it is on `PATH`.

Optional fragments, one at a time, with `KPLAY_REBUILD=1`:

| Variable | Fragment | Boot with |
| --- | --- | --- |
| `KPLAY_KASAN=1` | `kernel/kasan.fragment` | `make qemu KPLAY_MEM=2048` |
| `KPLAY_LOCKDEP=1` | `kernel/lockdep.fragment` | normal RAM |
| `KPLAY_KCSAN=1` | `kernel/kcsan.fragment` | normal RAM, then the racy mode in exercise 05 |

## Rootfs and 9p

`make rootfs` copies a static busybox into `build/rootfs`, links every applet with a relative symlink (`sh` → `busybox`, not a host path), and packs a newc cpio. `/dev/console` is written into the archive by `scripts/pack-initramfs.py` because `mknod` needs `CAP_MKNOD`, which a container often does not have.

`make qemu` shares the repo through virtio-9p:

- host path: the repo root
- guest mount: `/mnt/host`
- tag: `hostshare`
- security model: `mapped-file` (works without root on the host)

9p, virtio-pci, and the 8250 console are `=y` in the fragment, not `=m`. The guest has to mount the share before it can `insmod` a module that lives on the share.

If the mount fails, the guest prints `kplay: 9p mount failed` and `/proc/config.gz` (or `zcat`) will show whether `CONFIG_9P_FS` and `CONFIG_NET_9P_VIRTIO` are `y`.

`build/rootfs-extra/` is copied into the image if you create it. That is the bake-in path when you cannot use 9p. Re-run `make rootfs` after changing it. Day to day you do not need it: rebuild the `.ko` on the host and `insmod` the new file from `/mnt/host`.

## QEMU

```sh
make qemu                 # interactive shell
make qemu-gdb             # -s -S, gdb on :1234
make test-vm EX=01-hello  # run one acceptance test and exit
KPLAY_MEM=2048 make qemu
KPLAY_SMP=2 make qemu     # default is already 2
```

KVM is used when `/dev/kvm` is readable and writable. Otherwise QEMU prints that it is using TCG and boots anyway.

`KPLAY_TEST` is set by `scripts/test-in-vm.sh`. The init script runs the matching `test.sh`, writes `build/vm-test.status`, and reboots. QEMU is started with `-no-reboot` in that mode so the process exits. `panic=1` is on the test command line so a fatal oops does not sit at a prompt forever. The interactive command line does not set `panic=1`; you want the oops to stay on screen.

Exit an interactive guest with `poweroff -f` or Ctrl-a then x.

## gdb

```sh
gdb -q "$(cat build/kdir)/vmlinux" -ex 'target remote :1234'
```

`vmlinux` is the uncompressed ELF with symbols. `bzImage` is not. `nokaslr` is already on the kernel command line. Module symbols show up after `insmod`; the kernel's `lx-symbols` helper needs `CONFIG_GDB_SCRIPTS`, which the fragment requests.

## Docker

`docker/Dockerfile` is an Ubuntu 24.04 image with the same toolchain, including `linux-headers-generic` so `make check-skeleton` works before `make kernel`.

The container uses the host kernel. `insmod` inside it inserts a module into the host, and the headers package matches the image's kernel, not the host's. Build the guest and test in QEMU. Do not load lab modules on the host from this container.

`.devcontainer/devcontainer.json` builds that image. Pass `/dev/kvm` into the container yourself if you want KVM; the file does not turn on `--privileged`.

## Troubleshooting

| Symptom | Cause |
| --- | --- |
| `Invalid module format` | `.ko` built against a different version than `uname -r` in the guest. Rebuild with `build/kdir`. |
| `kplay: 9p mount failed` | 9p or virtio not built-in. Check the fragment and `KPLAY_BASE=defconfig`. |
| Guest prints nothing | Serial console not built-in, or you are not on ttyS0. The append line is `console=ttyS0,115200`. |
| `Failed to execute /init (error -8)` | The kernel and busybox are different ABIs. The guest must be `CONFIG_64BIT`. `modinfo` on a module should show `vermagic` containing `6.18.66-kplay SMP`, not `686`. |
| `rmmod` hangs | kthread not checking `kthread_should_stop`, or the `task_struct *` was not saved. |
| `make kernel` says an option is not `=y` | The base config dropped a `depends on`. Use `KPLAY_BASE=defconfig`. |
| Test passes on the host and fails in the guest | You tested a different `.ko` than the one on `/mnt/host`. `make clean` and rebuild. |
| `echo 1 > /sys/...` returns `Operation not supported` | That store is still the `TODO`. `-EOPNOTSUPP` is the skeleton. |
