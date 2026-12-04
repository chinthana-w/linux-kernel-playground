# 06 — kmalloc, vmalloc, slab, copy_from_user

## Objectives

- Choose an allocator from the size and the lifetime, not from habit.
- Copy a struct and a buffer from userspace without trusting either.
- Free with the matching function. `kfree()` of a `vmalloc` pointer is its own bug.

## Background

| Allocator | Use | Free | May sleep with this flag |
| --- | --- | --- | --- |
| `kmalloc` / `kzalloc` | small, physically contiguous | `kfree` | `GFP_KERNEL` yes, `GFP_ATOMIC` no |
| `vmalloc` / `vzalloc` | large, virtually contiguous | `vfree` | yes |
| `kmem_cache_alloc` | many objects of one size | `kmem_cache_free` | same GFP rules |

This ioctl is process context. `GFP_KERNEL` is the right flag. `GFP_ATOMIC` is for atomic context, where you cannot sleep and you are more likely to fail. Do not "be safe" by using `GFP_ATOMIC` here. You will hide allocation failures and you will not learn the flag you actually want.

The cutover in this lab is `KPLAY_KMALLOC_MAX` (16 KiB). At or below that, `kmalloc`. Above it, `vmalloc`. Anything above `KPLAY_MEM_MAX` (8 MiB) is `-EINVAL`. The cache in `state.cache` is created for you: objects of `KPLAY_CACHE_SIZE` (64) bytes, freed with `kmem_cache_free`, never `kfree`.

`struct kplay_mem_xfer` carries a user address as a `__u64` so the struct layout does not depend on pointer width. Cast it to `void __user *` at the `copy_*_user` call. Do not cast it to `void *` and dereference it. A bad address must return `-EFAULT`. The test passes `(void *)1`, which is a fault, not a NULL check you can special-case.

`mem_lock` is a mutex. Take it around the `state` fields. Do not take it, then call `copy_from_user`, then allocate with `GFP_KERNEL`, if you also hold a spinlock; you do not have a spinlock here, so the mutex across the copy is fine. Allocate before you publish `state.buf`, and set `state.backend` only after the allocator returns. Exit calls `kplay_mem_release_buf()`, which trusts `backend`.

## Tasks

Implement the helpers in `mem_kplay.c`. The ioctl switch is already wired. Each helper's comment is the contract, including:

- `ALLOC` / `FREE` / `INFO` for the big buffer
- `WRITE` / `READ` of an offset and length inside that buffer
- `CACHE_GET` / `CACHE_PUT` / `CACHE_WRITE` / `CACHE_READ` for the one slab object
- `-EBUSY` if the buffer or the slab object is already held
- `-EINVAL` on a double free, a zero size, or a range that does not fit

## Build and run

```sh
make -C exercises/06-memory test_user
make test-vm EX=06-memory
```

## Acceptance

`test_user` checks the kmalloc path (128 bytes, pattern round-trip), `EFAULT` on a bad user pointer, `EBUSY` on a second alloc, `EINVAL` on a double free, the vmalloc path (200000 bytes), and the slab object round-trip. `INFO` reports `KPLAY_BACKEND_KMALLOC` or `KPLAY_BACKEND_VMALLOC` and `cache_size == 64`.

The skeleton returns `-EOPNOTSUPP` from every helper. The first ioctl fails.

## Hints

- `get_user(size, (__u32 __user *)arg)` for `ALLOC`.
- `offset + len < offset` is the overflow check before you compare against `state.size`.
- `vzalloc()` and `kzalloc()` save you a `memset`.
- On the write path, if you `copy_from_user` straight into the live buffer, a fault in the middle can tear it. The test's bad pointer faults on the first byte. A bounce buffer is the cleaner habit.

## Read

- [Memory allocation](https://docs.kernel.org/core-api/memory-allocation.html)
- Kernel tree: `Documentation/core-api/memory-allocation.rst`, `include/linux/slab.h`, `include/linux/uaccess.h`
- LDD3 chapter 8 is still the right mental model (kmalloc vs vmalloc, GFP flags) and predates `kvmalloc()`, `kvfree()`, and the current slab-flag names. `kvmalloc()` is worth knowing after this lab: it picks for you. This lab makes you pick so the choice is visible.
