# Kernel development cheat sheet

For someone who already writes C. The failure mode here is not syntax. It is context: which memory you may touch, and whether you are allowed to sleep.

## May I sleep?

| You are in | Sleep | Examples |
| --- | --- | --- |
| syscall, `module_init`, kthread, workqueue, sysfs store | yes | `mutex_lock`, `kmalloc(GFP_KERNEL)`, `copy_from_user` |
| spinlock held, timer callback, hardirq, softirq | no | `atomic_inc`, `kmalloc(GFP_ATOMIC)`, `spin_lock` |

`copy_from_user` can fault and sleep. It is forbidden under a spinlock. A mutex may be held across it.

## Return values

- Functions that return an error code return `0` or `-errno` (`-EINVAL`, `-ENOMEM`, `-EFAULT`, `-EBUSY`, `-ENOTTY`). Not a positive errno.
- `copy_to_user` / `copy_from_user` return how many bytes were **not** copied. `0` is success. You turn a non-zero into `-EFAULT`.
- Pointer-returning functions return `ERR_PTR(-ENOMEM)` on failure, not NULL, when the API says so (`kthread_run`). Test with `IS_ERR`, read with `PTR_ERR`. NULL and `ERR_PTR` are different.

`-ENOTTY` means "this ioctl is not mine." `-EINVAL` means "it is mine and the argument is wrong." `-ENOSYS` means "this system call does not exist" and checkpatch will complain if you return it from a driver.

## Printk

```c
pr_err("kplay: something failed: %d\n", ret);
pr_info("kplay: ready\n");
pr_debug("kplay: event id=%d\n", id);   /* off until dynamic debug enables it */
```

Do not define `pr_fmt` unless you mean to prefix every line. Levels: `pr_emerg` down to `pr_debug`. `dmesg` shows them. The test strings in this repo are matched exactly, including the `kplay:` prefix.

## Module skeleton

```c
// SPDX-License-Identifier: GPL-2.0
#include <linux/init.h>
#include <linux/module.h>

static int __init foo_init(void) { return 0; }
static void __exit foo_exit(void) { }
module_init(foo_init);
module_exit(foo_exit);
MODULE_LICENSE("GPL");
```

`MODULE_LICENSE("GPL")` is the loader's tag for GPL-only symbols. The file's SPDX line is `GPL-2.0`. A `charp` module parameter is mode `0444` because you must not write through that pointer after load. An `int` parameter may be `0644`.

Out of tree:

```sh
make -C /path/to/kernel M=$PWD modules
sudo insmod foo.ko
sudo rmmod foo
```

The `.ko` loads only into the kernel it was built against. A mismatch is "disagrees about version of symbol" or an invalid module format. Rebuild against `build/kdir` for the guest.

## User pointers

```c
if (copy_from_user(kbuf, ubuf, len))
        return -EFAULT;
```

Annotate the argument `void __user *` so sparse can see a mistake. Never `memcpy` from a user address. Sysfs `store` is the exception you will trip over: that buffer is already in the kernel. `copy_from_user` there is wrong.

## Allocators

| Need | Call | Free |
| --- | --- | --- |
| small, contiguous | `kmalloc` / `kzalloc` | `kfree` |
| large | `vmalloc` / `vzalloc` | `vfree` |
| many same-sized objects | `kmem_cache_alloc` | `kmem_cache_free` |
| either, and you do not want to choose | `kvmalloc` | `kvfree` |

`GFP_KERNEL` sleeps and is what process context wants. `GFP_ATOMIC` does not sleep and fails more often. Free with the matching function. `kfree(vmalloc_ptr)` is not a style nit.

Zero the object or use the `z` variant. Kernel stack is small (on x86_64, a few pages). A 4 KiB array on the stack is a bug; allocate it.

## Locking

| Primitive | Sleep while held? | Use |
| --- | --- | --- |
| `spinlock_t` | no | short critical section, any context that does not already hold a sleeping lock |
| `mutex` | yes (process only) | the default when you might sleep |
| `atomic_t` | n/a | a single counter |
| RCU read side | no sleeping in a non-preemptible RCU section unless you know the flavor | walks that must not block the writer |

`READ_ONCE` / `WRITE_ONCE` stop the compiler from deleting or merging accesses. They do not make a read-modify-write atomic. The racy loop in exercise 05 is the demonstration.

RCU: update under a lock with `list_add_rcu` / `list_del_rcu`. Readers use `rcu_read_lock` and `list_for_each_entry_rcu`. Free with `kfree_rcu` after `list_del_rcu`, not `kfree`.

Lock ordering is a resource. Taking A then B in one place and B then A in another deadlocks when two CPUs meet. Same-thread ABBA does not deadlock and lockdep reports it anyway. That is exercise 07's specimen.

## Deferred work

- `schedule_work` / `flush_work`: process context. `flush_work` sleeps.
- `timer_setup` / `mod_timer`: callback is softirq. Re-arm with `mod_timer`. On module exit use `timer_shutdown_sync` so the callback cannot re-arm into freed code.
- `kthread_run`: loop on `kthread_should_stop()`, sleep with `msleep_interruptible`, stop with `kthread_stop`. Keep the `task_struct *`.

Tasklets are legacy. Do not add one.

## Build, load, look

```sh
lsmod
rmmod kplay_whatever
dmesg -w
cat /proc/kplay_status
ls /sys/kernel/kplay
echo 'module dbg_kplay +p' > /sys/kernel/debug/dynamic_debug/control
```

`/proc/config.gz` on the playground guest is the config you actually booted (`CONFIG_IKCONFIG_PROC`).

## Oops, in the order you read it

1. First line: fault class and the bad address.
2. `CR2`: the address the page fault recorded. It should match.
3. `RIP: function+offset/size`: the instruction, not the data address.
4. Registers. A NULL deref often shows up as a zero register that was the address operand.
5. Call trace, top of `<TASK>` first. That is the caller chain.
6. `Tainted:` letters. [Table](https://docs.kernel.org/admin-guide/tainted-kernels.html). `O` means an out-of-tree module was loaded. `G` means it was GPL-compatible.

`scripts/decode_stacktrace.sh vmlinux` when you only have raw addresses. Boot with `nokaslr` (this repo's QEMU line already does) or the addresses will not match the ELF.

## Style

Tabs, width 8. Lines at or under 100 columns. No new typedefs for structs. Cleanup with `goto` to the unwind labels, in reverse order of acquisition. `checkpatch.pl` is the mechanical pass; it is not a design review.

## Docs that stay true

- https://docs.kernel.org/ — start at core-api, driver-api, locking, process
- https://kernelnewbies.org/
- LDD3 (https://lwn.net/Kernel/LDD3/) is worth reading once, with the caveats in each exercise README. It is from 2005: `ioctl` is now `unlocked_ioctl`, proc uses `proc_ops` / `proc_create_single`, sleeping locks are mutexes, `class_create` lost its owner argument, and `kthread_run` replaced `kernel_thread` for this kind of work.
