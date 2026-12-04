# Exercises

Do these in order. Each README is the assignment. The `.c` file has the registration and the cleanup; `TODO(you)` is the part you write. `test.sh` fails until that part matches the contract in the comment.

| Dir | Module | Test |
| --- | --- | --- |
| [01-hello](01-hello/README.md) | `hello_kplay.ko` | dmesg text and a rejected parameter |
| [02-chardev](02-chardev/README.md) | `char_kplay.ko` | `/dev/kplay_pipe` read, write, ioctl |
| [03-proc-sysfs](03-proc-sysfs/README.md) | `proc_kplay.ko` | `/proc/kplay_status`, `/sys/kernel/kplay/` |
| [04-threads](04-threads/README.md) | `thread_kplay.ko` | one counter, three contexts |
| [05-locking](05-locking/README.md) | `lock_kplay.ko` | mutex, atomic, RCU list. Race is manual |
| [06-memory](06-memory/README.md) | `mem_kplay.ko` | kmalloc, vmalloc, slab, user copies |
| [07-debugging](07-debugging/README.md) | `dbg_kplay.ko` | dynamic debug is automated; the rest is a lab notebook |
| [08-capstone](08-capstone/README.md) | `vtemp_kplay.ko` | virtual sensor, then an upstream-style patch |

From the repo root, after `make kernel`:

```sh
make -C exercises/01-hello
make test-vm EX=01-hello
```

Build against a different tree with `make -C exercises/01-hello KDIR=/path/to/kernel`. The module will only load into that kernel.
