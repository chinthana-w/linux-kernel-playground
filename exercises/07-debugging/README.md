# 07 — Debugging

## Objectives

- Turn a `pr_debug` on at runtime without rebuilding (dynamic debug).
- Follow one function with ftrace.
- Read an oops: fault type, faulting address, register, symbol, call trace, taint flags.
- Optionally boot with KASAN or lockdep and provoke the specimen that matches.
- Attach gdb to the paused QEMU guest.

The automated test covers only the dynamic-debug line. The rest is a notebook you write at `NOTES.md` (gitignored; start from `NOTES.md.template`). The point of the notebook is that you did the reading, not that a script grepped it.

## Dynamic debug

`pr_debug()` compiles to almost nothing until the callsite is enabled. In the guest (or on a kernel built with `CONFIG_DYNAMIC_DEBUG`):

```sh
mount -t debugfs none /sys/kernel/debug
echo 'module dbg_kplay +p' > /sys/kernel/debug/dynamic_debug/control
echo ping > /sys/kernel/debug/kplay_dbg/trigger
dmesg | tail
```

The line you need is exactly `kplay_dbg: event id=1`. Implement it in `kplay_on_ping()`. Do not switch it to `pr_info`. That would pass a weaker test and skip the lab.

`test.sh` does those steps. It fails while `kplay_on_ping()` is empty.

## ftrace

With the same module loaded and the ping callsite still boring, turn on the function tracer. This is manual. Record the first and last lines of `trace` in `NOTES.md`.

```sh
cd /sys/kernel/debug/tracing
echo nop > current_tracer
echo kplay_on_ping > set_ftrace_filter
echo function > current_tracer
echo 1 > tracing_on
echo ping > /sys/kernel/debug/kplay_dbg/trigger
echo 0 > tracing_on
cat trace
```

The playground kernel enables `CONFIG_FUNCTION_TRACER`. A distro kernel often does too. If `set_ftrace_filter` does not exist, say so in the notes and do not pretend you saw a trace.

## Oops

`docs/samples/oops-lab.txt` is a synthetic x86_64 oops in the shape the kernel actually prints. The symbol names are filled in the way `CONFIG_KALLSYMS` would fill them. Answer, in `NOTES.md`:

1. What class of fault is the first line describing, and what address faulted?
2. Which instruction pointer register is it, and which function and offset does `RIP` name?
3. Which general-purpose register is zero and is the one a `NULL` load would use here? Say why you think so from the oops, not from the filename.
4. Name the three functions above `kplay_example_bug` on the call trace.
5. What do the taint letters after `Tainted:` mean? The table is [tainted kernels](https://docs.kernel.org/admin-guide/tainted-kernels.html).

One field is walked for you, so the rest is you reading the same way: the first line names the fault class and the address. `CR2` is the address the page-fault hardware captured. It matches that line when the fault is a bad load or store. `RIP` is not the faulting data address. It is the instruction that was executing.

When you have your own oops and only raw addresses, the kernel tree's `scripts/decode_stacktrace.sh` plus `vmlinux` (and `CONFIG_DEBUG_INFO`) turns them back into `function+offset`. `nokaslr` is already on the guest command line so the addresses match the ELF.

## KASAN

Rebuild the guest with the sanitizer and more RAM:

```sh
make kernel KPLAY_KASAN=1 KPLAY_REBUILD=1
make qemu KPLAY_MEM=2048
```

`kplay_deliberate_oob()` allocates 16 bytes and writes index 16. It runs only if you `echo oob > .../trigger`. Do this in QEMU, not on the host. Save the KASAN report (the function, the size, the offset) in `NOTES.md`, then fix the index so the store stays inside the object. The index is returned from `kplay_oob_index()` so the compiler does not delete the bug before KASAN sees it.

## Lockdep

`abba_example.c` is not in `obj-m`. It takes `lock_a` then `lock_b`, drops both, then takes them in the other order, all on one thread. That does not deadlock. Lockdep still reports the inverted order, which is what would deadlock if two threads each held one.

```sh
make kernel KPLAY_LOCKDEP=1 KPLAY_REBUILD=1
```

Add `obj-m += abba_example.o` next to `dbg_kplay.o`, build, `insmod` in the guest, copy the lockdep warning into `NOTES.md`, and remove the `obj-m` line so the default build is unchanged.

`CONFIG_PROVE_LOCKING` is the switch. It is off in the normal guest because it slows everything down.

## gdb

```sh
make qemu-gdb
```

QEMU waits (`-S`) and listens on `tcp::1234` (`-s`). In another shell, using the `vmlinux` next to the bzImage (`build/kdir`):

```sh
gdb -q "$(cat build/kdir)/vmlinux" -ex 'target remote :1234'
```

`nokaslr` is already set. `continue` boots. Break on your function after the module is loaded (`break kplay_on_ping` once the symbol exists; `lx-symbols` from the kernel's gdb scripts loads module addresses if `CONFIG_GDB_SCRIPTS` made it into the build). Write down the breakpoint hit in `NOTES.md`.

If gdb says the symbol is missing, the module was not loaded yet, or you attached to a different `vmlinux` than the one you booted.

## Build and run

```sh
make -C exercises/07-debugging
make test-vm EX=07-debugging
```

## Acceptance

- `test.sh` passes (the `pr_debug` line).
- `NOTES.md` answers the five oops questions and records either an ftrace snippet or a clear statement that the tracer was not available.
- KASAN, lockdep, and gdb are part of the lab if you built the matching kernel. If you skip one, say which and why in the notes. Do not claim it on the skills list.

## Read

- [Dynamic debug](https://docs.kernel.org/admin-guide/dynamic-debug-howto.html)
- [ftrace](https://docs.kernel.org/trace/ftrace.html)
- [KASAN](https://docs.kernel.org/dev-tools/kasan.html)
- [lockdep](https://docs.kernel.org/locking/lockdep-design.html)
- [gdb and the kernel](https://docs.kernel.org/dev-tools/gdb-kernel-debugging.html)
- [Decoding an oops](https://docs.kernel.org/admin-guide/bug-hunting.html)
