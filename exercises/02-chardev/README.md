# 02 — Misc device, read, write, ioctl

## Objectives

- Publish a character device without writing a `cdev` or a class. `misc_register()` does both and devtmpfs creates `/dev/kplay_pipe`.
- Implement `file_operations`: `.read`, `.write`, `.unlocked_ioctl`.
- Move bytes with `copy_to_user` / `copy_from_user`. A user pointer is not a kernel pointer.
- Keep `*ppos` honest so `cat` terminates.

## Background

`struct file_operations` is the driver's system-call table. The VFS calls you with a `__user` pointer and a length. You never dereference that pointer. `copy_to_user()` returns the number of bytes it could not copy; zero means success, and the error you return to userspace is `-EFAULT`.

`pipe_lock` is a mutex. Mutexes sleep, and `copy_to_user` can sleep (the user page may be faulted in). Holding the mutex across the copy is legal. A spinlock there is not: you would schedule while atomic the first time the page is not resident.

LDD3's `ioctl` member is gone. The method is `.unlocked_ioctl`. The old `.ioctl` held the big kernel lock. Unknown commands return `-ENOTTY`, not `-EINVAL`. `-EINVAL` means "I know this command and the argument is nonsense."

## Tasks

`char_kplay.c` already registers the misc device. Fill in the three methods. The contract is in the `TODO(you)` comments and in `kplay_pipe.h`.

- One slot, `KPLAY_PIPE_MAX` bytes. A write replaces the slot. It does not append.
- A zero-length write clears the slot.
- An oversize write returns `-EINVAL` and leaves the previous bytes alone.
- `read` honors `*ppos` and returns 0 at the end.
- `KPLAY_PIPE_IOC_CLEAR` and `KPLAY_PIPE_IOC_GET_LEN` behave as the header says.

## Build and run

```sh
make -C exercises/02-chardev
make -C exercises/02-chardev test_user          # host
make -C exercises/02-chardev test_user.static   # guest (needs musl-gcc)
sudo sh exercises/02-chardev/test.sh            # this kernel; can panic it
make test-vm EX=02-chardev                      # QEMU
```

## Acceptance

`test.sh` passes when `test_user` reports every `ok:` line: partial reads, EOF, replace-not-append, rejected oversize write, `EFAULT` on a bad pointer, clear and `GET_LEN`.

The skeleton's methods return `-EOPNOTSUPP`, so the first write fails. That is the start of the exercise.

## Hints

- `copy_to_user()`'s return value is not `-EFAULT`. Compare it to zero, then return `-EFAULT` yourself.
- Update `*ppos` by the number of bytes you actually copied.
- `put_user(len, (__u32 __user *)arg)` is the small version of `copy_to_user` for a single integer.
- `simple_read_from_buffer()` is a one-line way to get `*ppos` right. Use it only after you can explain what it does. The ioctl path is still yours.

## Read

- [Driver basics](https://docs.kernel.org/driver-api/basics.html) and `include/linux/fs.h` (`struct file_operations`)
- [ioctl numbers](https://docs.kernel.org/userspace-api/ioctl/ioctl-number.rst)
- Kernel tree: `samples/vfs/` if you want another small example, and `drivers/char/mem.c` for a real misc device
- LDD3 chapter 3 describes the right shape (`file_operations`, `copy_to_user`) and the wrong `ioctl` / `register_chrdev` details. The book is from 2005.
