# 08 — Virtual sensor, then a real patch

## Objectives

- Put the earlier labs in one driver: misc device, proc file, sysfs, kthread, mutex, ioctl.
- Match a boring, exact output format so a wrong formula is distinguishable from a wrong lifetime.
- Produce an upstream-style patch locally and know why this lab module is not that patch.

## The device

`/dev/kplay_vtemp` is a fake temperature sensor.

- Writing `1` to `/sys/kernel/kplay_vtemp/enable` starts `vtemp_thread`. Writing `0` stops it. `kplay_vtemp_stop()` is already written; `kplay_vtemp_start()` is not. Store the `task_struct *` in `sample_task` or exit cannot stop the thread.
- Each sample does `atomic_inc_return(&generation)` and sets `temp_mC = 20000 + (generation % 1000)`. Generation 1 is 20001, generation 2 is 20002, generation 1000 is 20000.
- Under `vtemp_lock`, record the latest temperature and push `{gen, temp}` into the ring of `KPLAY_VTEMP_RING` entries. `ring_head` is the next write. `ring_count` caps at 16. When the ring is full, the oldest entry is the one `ring_head` is about to overwrite.
- Sleep with `msleep_interruptible(sampling_ms)` after you drop the lock. `sampling_ms` is already a working attribute (10..5000). Do not sleep while holding `vtemp_lock`.
- `read` on the device returns `temp_mC: <latest>\n` and honors `*ppos`, so a second read returns 0.
- `/proc/kplay_vtemp` lists stored samples, oldest first, one per line: `gen=<u64> temp_mC=<s32>`.
- `KPLAY_VTEMP_IOC_RESET` stops the thread, zeroes the ring and `latest_temp`, and `atomic_set(&generation, 0)`. The sampler stays stopped.

`/sys/kernel/kplay_vtemp/generation` is already wired to the atomic. If that file climbs and the proc file stays empty, the thread is running and `history_show()` is still the TODO.

## Build and run

```sh
make -C exercises/08-capstone
make -C exercises/08-capstone test_user.static
make test-vm EX=08-capstone
```

## Acceptance

`test.sh` enables the sampler, waits until `generation` is at least 2, checks that `/proc/kplay_vtemp` contains the matching `gen=` line, then `test_user` checks the device format, EOF on the second read, and reset (generation 0, temperature 0, sampler stopped).

The skeleton's `enable` store fails with `-EOPNOTSUPP`. The test stops there.

## Upstream drill

This module is a teaching driver. Do not mail it to linux-kernel. A first patch is a small fix to code that is already in the tree.

Follow [docs/upstream-first-patch.md](../../docs/upstream-first-patch.md) and record, in `NOTES.md`:

1. `scripts/checkpatch.pl` output on `vtemp_kplay.c` after you are done, and which warnings you fixed.
2. `scripts/get_maintainer.pl -f` on one real file in the kernel tree (try `drivers/char/mem.c`). You are not emailing those people.
3. One local commit created with `git commit -s`, and `git format-patch -1` output you have read. The subject is imperative and wrapped, the body says why, and the trailer has your `Signed-off-by`.

Sending the mail is optional and only makes sense when the diff fixes something real. The lab is done when you can read your own patch the way a maintainer would.

## Hints

- `simple_read_from_buffer()` is fair game for the device read. The ring indexing is the part to write by hand.
- `kthread_run()` returns `ERR_PTR(-ENOMEM)` on failure, not NULL. `IS_ERR` then `PTR_ERR`.
- Reset must `kplay_vtemp_stop()` before it zeroes `generation`, or the thread will bump the counter again before the test reads it.

## Read

- The earlier exercise READMEs. This lab does not introduce a new subsystem.
- [Submitting patches](https://docs.kernel.org/process/submitting-patches.html)
- [Coding style](https://docs.kernel.org/process/coding-style.html)
- [KernelNewbies: first kernel patch](https://kernelnewbies.org/KernelFirstPatch)
