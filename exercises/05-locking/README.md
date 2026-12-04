# 05 — Races, mutexes, atomics, RCU

## Objectives

- Watch a data race lose updates, and see why `READ_ONCE` does not fix it.
- Protect the same counter with a mutex and with `atomic_t`.
- Publish and reclaim a linked list with RCU so a reader does not take the writer's lock.

If you have spent time on clock-domain crossings: a data race is an unsynchronized crossing. A spinlock is an arbiter you cannot sleep inside. A mutex is an arbiter you can. RCU is closer to a double buffer: readers walk the current copy, the writer waits a grace period before freeing the old one.

## Background

Four kthreads each apply `iterations` updates (the test uses 100).

The `racy` branch is finished on purpose. Do not "fix" it in place. `READ_ONCE` / `WRITE_ONCE` stop the compiler from turning the loop into one `+= n`, which would hide the bug and still be wrong. They are not atomic read-modify-write. `schedule()` widens the window so two vCPUs actually interleave. Run it yourself:

```sh
echo 10000 > /sys/kernel/kplay_lock/iterations
echo racy > /sys/kernel/kplay_lock/run
cat /proc/kplay_lock
```

`shared` should usually be less than `4 * iterations`. If it matches, raise the iteration count. The acceptance test does not check this mode, because a race is not a stable oracle.

`locked` uses `kplay_mutex`. This kthread is process context, so a mutex is legal. Hold it across the whole loop, not across `schedule()`. A spinlock would also be correct for such a short section; the lab asks for the mutex so you write one of each.

`atomic` uses `atomic_inc()`. No lock. The atomic is the critical section.

The RCU list is separate. Writers take `kplay_names_lock` only to splice the node. Readers in `names_show()` take `rcu_read_lock()` and walk with `list_for_each_entry_rcu()`. `kfree()` right after `list_del_rcu()` is a use-after-free: a reader may still be on that node. `kfree_rcu(node, rcu)` waits until every pre-existing reader has dropped `rcu_read_lock()`. Allocate with `GFP_KERNEL` before you take the spinlock. `GFP_KERNEL` may sleep, and sleeping under a spinlock is the bug `CONFIG_DEBUG_ATOMIC_SLEEP` exists to catch.

Exit already calls `synchronize_rcu()` and then frees whatever remains. That is safe only because proc and sysfs are gone, so no new reader enters. Your delete path still uses `kfree_rcu` while the module is live.

## Tasks

In `lock_kplay.c`:

1. `kplay_locked_add()` adds `n` under `kplay_mutex`, one increment at a time.
2. `kplay_atomic_add()` does `atomic_inc()` `n` times.
3. `kplay_rcu_add()` inserts a name or returns `-EEXIST`.
4. `kplay_rcu_del()` removes a name with `list_del_rcu` + `kfree_rcu`, or returns `-ENOENT`.
5. `names_show()` prints one name per line inside an RCU read-side section.

Leave the `mode == 0` branch alone.

## Build and run

```sh
make -C exercises/05-locking
make test-vm EX=05-locking
```

Boot with `-smp 2` (the default in `scripts/run-qemu.sh`) before you judge the racy mode. One CPU can still preempt, but two CPUs make the loss obvious.

Optional: `make kernel KPLAY_KCSAN=1` and run the racy mode. KCSAN should report it. The fragment is `kernel/kcsan.fragment`.

## Acceptance

With `iterations` set to 100:

- `echo locked > run` then `/proc/kplay_lock` shows `shared: 400`
- `echo atomic > run` shows `atomic: 400`
- adding `alpha` and `beta` lists both, a second `alpha` fails, deleting `alpha` leaves `beta`

The skeleton's add returns `-EOPNOTSUPP` and the locked counter stays 0. The test fails on the locked counter first.

## Hints

- `mutex_lock(&kplay_mutex); for (...) shared_counter++; mutex_unlock(&kplay_mutex);`
- Under the spinlock, `list_for_each_entry()` (the non-RCU one) is fine for the duplicate check. You hold the lock that excludes writers.
- `strscpy(node->name, name, sizeof(node->name));`
- The store helpers already strip the newline before they call you.

## Read

- [Locking](https://docs.kernel.org/locking/index.html), in particular [mutexes](https://docs.kernel.org/locking/mutex-design.html) and [spinlocks](https://docs.kernel.org/locking/spinlocks.html)
- [RCU](https://docs.kernel.org/RCU/whatisRCU.html)
- Kernel tree: `Documentation/RCU/whatisRCU.rst`, `include/linux/rculist.h`
- LDD3 chapter 5 uses semaphores as the default sleeping lock. The kernel's default is a mutex. Semaphores still exist for counting cases. Do not reach for one here.
