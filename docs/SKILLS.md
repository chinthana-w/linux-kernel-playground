# Skills this playground demonstrates

Use this after the work is done, not as a list of topics you read about. A line belongs on a resume when the exercise test passes and you can explain the code you wrote without the `TODO` comment in front of you. "Completed a tutorial" is not one of these lines.

The honest summary, once 01 through 08 are actually finished:

> Implemented out-of-tree Linux kernel modules (character device, sysfs, kthread, mutex/atomic/RCU, kmalloc/vmalloc/slab) and debugged them with dynamic debug, ftrace, and QEMU/gdb.

Drop any clause you did not do. KASAN and lockdep are separate: claim them only if you booted those configs and can point at a report you captured.

## By exercise

### 01 — module, parameters, printk

You can say: built and loaded an out-of-tree module; used `module_param` and `pr_info`/`pr_err`; returned `-EINVAL` from `init` so `insmod` failed cleanly.

You should not say: kernel driver development, device drivers.

Evidence: `exercises/01-hello/test.sh` prints `PASS`.

### 02 — character device

You can say: misc character device with `read`/`write`/`unlocked_ioctl`, `copy_to_user`/`copy_from_user`, and explicit file-position handling.

You should not say: wrote a production driver, or "Linux kernel committer."

Evidence: `test_user` passes, including the `EFAULT` case.

### 03 — procfs and sysfs

You can say: exported state through procfs (`seq_file`) and a sysfs kobject attribute, including rejecting bad input in `store`.

Evidence: `exercises/03-proc-sysfs/test.sh` prints `PASS`.

### 04 — threads, workqueues, timers

You can say: scheduled work from process context, a deferrable timer (softirq), and a kthread; can explain which of those may sleep.

You should not say: real-time kernel, or scheduling-policy work. This lab does not set a scheduling class.

Evidence: the counter moves for `step`, `kick`, `arm`, and `start`.

### 05 — concurrency

You can say: reproduced a data race; fixed the same update with a mutex and with `atomic_t`; published a list with RCU (`list_add_rcu`, `kfree_rcu`, `rcu_read_lock`).

You should not say: designed a lock-free algorithm, or "RCU expert." This is a single list.

Evidence: locked and atomic counters match `4 * iterations`, and the proc list adds and deletes names. Mention the racy run only if you actually saw a short count.

### 06 — memory

You can say: chose `kmalloc` vs `vmalloc` vs a slab cache, used `GFP_KERNEL` in process context, and treated user pointers as untrusted (`copy_from_user`, `-EFAULT`).

Evidence: `exercises/06-memory/test_user` passes, including the vmalloc size and the bad pointer.

### 07 — debugging

You can say, for the parts you did: enabled a dynamic-debug callsite; recorded an ftrace function trace; read an oops (fault address, `RIP`, call trace, taint); optionally caught a KASAN out-of-bounds and a lockdep order violation; attached gdb to a QEMU kernel.

You should not say: kernel debugger author, or that you "know KASAN" if you did not boot it.

Evidence: `test.sh` passes, and `NOTES.md` has the oops answers plus whatever optional logs you captured.

### 08 — capstone and patch mechanics

You can say: wrote a small virtual device that combines a misc node, sysfs, a kthread, and a ring buffer; ran `checkpatch.pl`; produced a `git format-patch` with a `Signed-off-by`.

You should not say: "upstream kernel contributor" unless a maintainer merged a patch you sent. Preparing a patch and landing one are different sentences. Do not describe the lab module as an upstream submission. It is not one.

Evidence: `exercises/08-capstone/test.sh` prints `PASS`, and you can show the patch file.
