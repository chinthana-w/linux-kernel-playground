# 03 — procfs and sysfs

## Objectives

- Publish a read-only status file under `/proc` with `proc_create_single()` and a `seq_file` show function.
- Publish a read/write attribute under `/sys/kernel` with a kobject and `sysfs_emit()`.
- Notice that a sysfs store buffer is already kernel memory.

## Background

procfs is for human-readable kernel state. sysfs is for one value per file, tied to a kobject. Both are process context.

`proc_create_single()` builds the `proc_ops` (open / read / lseek / release) around your show function. You do not fill `struct proc_ops` by hand for a one-shot file. LDD3's `proc_dir_entry` file operations and the `.owner` field are gone; the proc layer pins the entry itself across `remove_proc_entry()`.

A sysfs `show` method must use `sysfs_emit()` (or `sysfs_emit_at()`). `sprintf()` into the page-sized buffer is how attributes overflow. A `store` method receives `count` bytes in a kernel buffer that is already NUL-terminated. `copy_from_user()` is the wrong tool. Return `count` on success, not the length after you strip the newline. A short return makes sysfs call you again with the tail.

`kobject_create_and_add()` plus `sysfs_create_group()` is the small version of a device attribute group. LDD3's `default_attrs` pointer was replaced by `default_groups`. This scaffold uses the group directly so you do not have to get the lifetime right on the first day. `kobject_put()` in exit is what frees it. Skip the put and the next load warns about a duplicate name, or worse.

## Tasks

The files are already created:

- `/sys/kernel/kplay/note`
- `/sys/kernel/kplay/enable`
- `/proc/kplay_status`

Implement the five `TODO(you)` functions in `proc_kplay.c`. `note_buf` and `enabled` are the storage.

`/proc/kplay_status` is exactly:

```
enable: 0
note: ready
```

after writing `ready` and `1`. No extra lines.

`enable` accepts only `0` and `1`. `kstrtouint()` allows one trailing newline, which is what `echo` sends.

## Build and run

```sh
make -C exercises/03-proc-sysfs
make test-vm EX=03-proc-sysfs
```

## Acceptance

`test.sh` writes the note and the enable flag, reads them back from sysfs, compares `/proc/kplay_status` to the two lines above, and checks that `2` is rejected.

The skeleton's show methods return the placeholder `TODO`, so the comparison fails.

## Hints

- Strip at most one trailing `\n` from the note. Do not use `strim()` unless you also want to drop other whitespace; the test does not send any.
- If the new note does not fit, return `-EINVAL` before you touch `note_buf`.
- `seq_printf(m, "enable: %d\nnote: %s\n", enabled, note_buf);` is the whole proc file.

## Read

- [sysfs](https://docs.kernel.org/filesystems/sysfs.html)
- [seq_file](https://docs.kernel.org/filesystems/seq_file.html)
- Kernel tree: `Documentation/filesystems/sysfs.rst`, `include/linux/sysfs.h` (`sysfs_emit`)
- LDD3 chapters 4 and 5 are useful as a map and wrong about the registration helpers. Trust the headers.
