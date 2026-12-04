# 04 — kthread, workqueue, timer

## Objectives

- Run the same increment from three contexts and know which ones may sleep.
- Start a kthread in a way that `rmmod` can stop it.
- Arm a timer from process context and re-arm it from the callback without sleeping there.

## Background

| Context | Who runs it | Sleep? | Mutex? |
| --- | --- | --- | --- |
| kthread | process | yes | yes |
| workqueue (`kick_fn`) | process (worker thread) | yes | yes |
| `timer_list` callback | softirq | no | no |

`kplay_tick_once()` is called from all three, so it has to be atomic-safe. `atomic_inc()` is. `mutex_lock()` is not, because the timer would try to sleep in softirq.

`kthread_stop()` sets a flag and wakes the thread. The loop condition is `kthread_should_stop()`. The sleep is `msleep_interruptible()` so the wake actually lands. `msleep()` (uninterruptible) ignores that wake and `kthread_stop()` waits until the sleep finishes anyway, which is merely late; a sleep that never ends deadlocks exit. The scaffold loop is already interruptible. Read it until you can say why, then add the tick.

`flush_work()` sleeps until `kick_fn` has finished. That is legal in the sysfs store and illegal in `tick_fn`. The store is scaffold on purpose: the lesson in the workqueue path is the body of `kick_fn`, and the flush is what makes the test deterministic.

On the way out of the module, `timer_shutdown_sync()` waits for the callback and refuses a re-arm. `timer_delete_sync()` (used by the `stop` attribute) can be armed again. Shutting down on exit is what keeps a callback from running inside a module you just unmapped.

## Tasks

In `thread_kplay.c`:

1. `kplay_tick_once()` does `atomic_inc(&tick_counter)`.
2. `kick_fn()` calls it.
3. `tick_fn()` calls it and, if `timer_on` is set, re-arms with `mod_timer()` and `timer_ms` (200).
4. `arm_store()` sets `timer_on` and arms the first fire. `-EBUSY` if it is already on.
5. `start_store()` runs `kplay_thread` via `kthread_run()` and stores the pointer in `kplay_task`. `-EBUSY` if it is already running. `PTR_ERR` if `kthread_run` fails.
6. The thread loop calls `kplay_tick_once()` once per iteration.

`/proc/kplay_counter` and the `stop` attribute are already implemented. `stop` is how the test separates the timer from the thread.

## Build and run

```sh
make -C exercises/04-threads
make test-vm EX=04-threads
```

## Acceptance

`test.sh` checks, in order:

- writing `step` increments the counter (your tick function)
- writing `kick` increments it again (the work item actually calls the tick)
- writing `arm` makes the counter climb across more than one second (the callback re-arms)
- writing `start` does the same via the kthread

The skeleton fails at the first check, immediately.

## Hints

- `mod_timer(&tick, jiffies + msecs_to_jiffies(timer_ms));`
- `READ_ONCE` / `WRITE_ONCE` on `timer_on`. The callback and `arm_store` run on different CPUs.
- If `rmmod` hangs, the thread is not seeing `kthread_should_stop()`, or `kplay_task` was never stored and exit cannot stop it. The second one is a use-after-unload if the thread is still in your function.

## Read

- [Workqueue](https://docs.kernel.org/core-api/workqueue.html)
- Kernel tree: `Documentation/timers/`, `include/linux/kthread.h`, `include/linux/timer.h`
- LDD3's `kernel_thread()` and task queues are obsolete. Use `kthread_run` and workqueues. Tasklets are still in the tree and are not what you want in new code.
