// SPDX-License-Identifier: GPL-2.0
/*
 * Exercise 04: a workqueue item, a timer, and a kthread sharing one counter.
 *
 * The three contexts are not interchangeable. A timer callback runs in
 * softirq (atomic) context: it must not sleep and must not take a mutex.
 * A workqueue item and a kthread run in process context and may sleep.
 * kplay_tick_once() is shared, so it has to be safe in all three. atomic_inc
 * is. mutex_lock is not.
 *
 * Scheduling the work, arming the timer, and starting the thread are the
 * TODOs, plus the body of the tick. Exit already stops whatever you started,
 * as long as you store the task_struct in kplay_task and only re-arm the
 * timer while timer_on is set.
 */

#include <linux/atomic.h>
#include <linux/delay.h>
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/kobject.h>
#include <linux/kthread.h>
#include <linux/module.h>
#include <linux/proc_fs.h>
#include <linux/sched.h>
#include <linux/seq_file.h>
#include <linux/sysfs.h>
#include <linux/timer.h>
#include <linux/workqueue.h>

static atomic_t tick_counter = ATOMIC_INIT(0);
static int timer_on;
static unsigned int timer_ms = 200;
static struct task_struct *kplay_task;
static struct work_struct kick_work;
static struct timer_list tick;

static void kplay_tick_once(void)
{
	/*
	 * TODO(you): atomic_inc(&tick_counter).
	 * Safe in process context and in the timer softirq. Do not sleep.
	 */
}

static void kick_fn(struct work_struct *work)
{
	/*
	 * TODO(you): call kplay_tick_once().
	 * This function is process context. kick_store() flushes it, so
	 * the counter has moved before the write() returns. flush_work()
	 * may sleep, which is why the flush lives in the sysfs store and
	 * not in the timer callback.
	 */
}

static void tick_fn(struct timer_list *t)
{
	/*
	 * TODO(you): call kplay_tick_once(). If READ_ONCE(timer_on) is
	 * non-zero, re-arm:
	 *   mod_timer(&tick, jiffies + msecs_to_jiffies(timer_ms));
	 * Softirq context. No mutex, no sleep, no kthread_stop.
	 */
	(void)READ_ONCE(timer_on);
	(void)timer_ms;
}

static int kplay_thread(void *data)
{
	while (!kthread_should_stop()) {
		/*
		 * TODO(you): call kplay_tick_once() once per loop.
		 * The sleep below is interruptible so kthread_stop() can
		 * wake it. An uninterruptible sleep here deadlocks exit.
		 */
		if (msleep_interruptible(200))
			break;
	}
	return 0;
}

static void kplay_stop_workers(bool shutting_down)
{
	WRITE_ONCE(timer_on, 0);
	/*
	 * timer_shutdown_sync() on the way out of the module: the callback
	 * must not be able to re-arm a timer whose code is about to be
	 * unmapped. timer_delete_sync() while the module stays resident so
	 * a later arm can call mod_timer again.
	 */
	if (shutting_down)
		timer_shutdown_sync(&tick);
	else
		timer_delete_sync(&tick);
	cancel_work_sync(&kick_work);
	if (kplay_task) {
		kthread_stop(kplay_task);
		kplay_task = NULL;
	}
}

static int counter_show(struct seq_file *m, void *v)
{
	seq_printf(m, "%d\n", atomic_read(&tick_counter));
	return 0;
}

static ssize_t step_store(struct kobject *kobj, struct kobj_attribute *attr,
			  const char *buf, size_t count)
{
	/* Direct call, so the test can see kplay_tick_once() without racing. */
	kplay_tick_once();
	return count;
}

static ssize_t kick_store(struct kobject *kobj, struct kobj_attribute *attr,
			  const char *buf, size_t count)
{
	schedule_work(&kick_work);
	flush_work(&kick_work);
	return count;
}

static ssize_t arm_store(struct kobject *kobj, struct kobj_attribute *attr,
			 const char *buf, size_t count)
{
	/*
	 * TODO(you): WRITE_ONCE(timer_on, 1) and arm the first fire with
	 * mod_timer(). Return count. The callback re-arms itself.
	 * Reject a second arm with -EBUSY if timer_on is already set.
	 */
	return -EOPNOTSUPP;
}

static ssize_t start_store(struct kobject *kobj, struct kobj_attribute *attr,
			   const char *buf, size_t count)
{
	/*
	 * TODO(you): if kplay_task is already set, return -EBUSY.
	 * Otherwise kthread_run(kplay_thread, NULL, "kplay_tick") and store
	 * the pointer in kplay_task. On IS_ERR, return PTR_ERR and leave
	 * kplay_task NULL. Return count on success.
	 *
	 * kplay_stop_workers() is what exit and the stop attribute call.
	 * If the pointer is not in kplay_task, the thread outlives rmmod.
	 */
	return -EOPNOTSUPP;
}

static ssize_t stop_store(struct kobject *kobj, struct kobj_attribute *attr,
			  const char *buf, size_t count)
{
	kplay_stop_workers(false);
	return count;
}

static struct kobj_attribute step_attr = __ATTR(step, 0200, NULL, step_store);
static struct kobj_attribute kick_attr = __ATTR(kick, 0200, NULL, kick_store);
static struct kobj_attribute arm_attr = __ATTR(arm, 0200, NULL, arm_store);
static struct kobj_attribute start_attr = __ATTR(start, 0200, NULL, start_store);
static struct kobj_attribute stop_attr = __ATTR(stop, 0200, NULL, stop_store);

static struct attribute *sched_attrs[] = {
	&step_attr.attr,
	&kick_attr.attr,
	&arm_attr.attr,
	&start_attr.attr,
	&stop_attr.attr,
	NULL,
};

static const struct attribute_group sched_group = {
	.attrs = sched_attrs,
};

static struct kobject *sched_kobj;

static int __init thread_kplay_init(void)
{
	int ret;

	INIT_WORK(&kick_work, kick_fn);
	timer_setup(&tick, tick_fn, 0);
	/* Referenced here so the thread function is part of the module image.
	 * start_store() is what actually calls kthread_run().
	 */
	if (0)
		kplay_task = kthread_run(kplay_thread, NULL, "kplay_tick");

	if (!proc_create_single("kplay_counter", 0444, NULL, counter_show))
		return -ENOMEM;

	sched_kobj = kobject_create_and_add("kplay_sched", kernel_kobj);
	if (!sched_kobj) {
		ret = -ENOMEM;
		goto err_proc;
	}
	ret = sysfs_create_group(sched_kobj, &sched_group);
	if (ret)
		goto err_kobj;
	return 0;

err_kobj:
	kobject_put(sched_kobj);
err_proc:
	remove_proc_entry("kplay_counter", NULL);
	return ret;
}

static void __exit thread_kplay_exit(void)
{
	kplay_stop_workers(true);
	remove_proc_entry("kplay_counter", NULL);
	sysfs_remove_group(sched_kobj, &sched_group);
	kobject_put(sched_kobj);
}

module_init(thread_kplay_init);
module_exit(thread_kplay_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Kernel playground student");
MODULE_DESCRIPTION("Exercise 04: kthread, workqueue, timer");
MODULE_VERSION("0.1");
