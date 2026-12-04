// SPDX-License-Identifier: GPL-2.0
/*
 * Exercise 05: a data race, a mutex, an atomic, and a small RCU list.
 *
 * The "racy" mode is a specimen. Leave it racy. The acceptance test never
 * runs it, because a race is not a reliable oracle. You run it by hand and
 * compare the counter with the locked and atomic modes.
 *
 * Four kthreads each apply `iterations` updates. iterations is capped so a
 * typo cannot pin the machine. The workers run in process context.
 */

#include <linux/atomic.h>
#include <linux/completion.h>
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/kobject.h>
#include <linux/kthread.h>
#include <linux/list.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/proc_fs.h>
#include <linux/rculist.h>
#include <linux/rcupdate.h>
#include <linux/sched.h>
#include <linux/seq_file.h>
#include <linux/slab.h>
#include <linux/spinlock.h>
#include <linux/string.h>
#include <linux/sysfs.h>

#define KPLAY_WORKERS	4
#define KPLAY_NAME_LEN	32

struct kplay_worker {
	int n;
	int mode;
	struct completion done;
};

struct kplay_name {
	struct list_head list;
	struct rcu_head rcu;
	char name[KPLAY_NAME_LEN];
};

static int shared_counter;
static atomic_t atomic_counter = ATOMIC_INIT(0);
static DEFINE_MUTEX(kplay_mutex);
static int iterations = 1000;

static LIST_HEAD(kplay_names);
static DEFINE_SPINLOCK(kplay_names_lock);

static void kplay_locked_add(int n)
{
	/*
	 * TODO(you): add n to shared_counter, one increment at a time,
	 * while holding kplay_mutex. Holding it across the whole loop is
	 * the right scope; taking it per increment is also correct and
	 * slower. Do not call schedule() with the mutex held.
	 *
	 * A spinlock would also be correct for this section. Use the mutex
	 * so this lab has both. The empty body below does not change the
	 * counter, which is why the test fails.
	 */
	(void)n;
	(void)mutex_is_locked(&kplay_mutex);
}

static void kplay_atomic_add(int n)
{
	/*
	 * TODO(you): atomic_inc(&atomic_counter) exactly n times.
	 * No mutex on this path. An atomic is the whole critical section.
	 */
	(void)n;
}

static int kplay_worker_fn(void *data)
{
	struct kplay_worker *w = data;
	int i;

	if (w->mode == 0) {
		/*
		 * Specimen. Do not fix this branch.
		 *
		 * READ_ONCE / WRITE_ONCE keep the compiler from collapsing
		 * the loop into `shared_counter += n`, which would hide the
		 * race. They are not a lock. schedule() widens the window
		 * so two vCPUs actually interleave.
		 */
		for (i = 0; i < w->n; i++) {
			int v = READ_ONCE(shared_counter);

			if ((i & 0xf) == 0)
				schedule();
			WRITE_ONCE(shared_counter, v + 1);
		}
	} else if (w->mode == 1) {
		kplay_locked_add(w->n);
	} else if (w->mode == 2) {
		kplay_atomic_add(w->n);
	}

	complete(&w->done);
	return 0;
}

static int kplay_run(int mode, int n)
{
	struct kplay_worker w[KPLAY_WORKERS];
	int i, started = 0;
	int ret = 0;

	WRITE_ONCE(shared_counter, 0);
	atomic_set(&atomic_counter, 0);

	for (i = 0; i < KPLAY_WORKERS; i++) {
		struct task_struct *task;

		w[i].n = n;
		w[i].mode = mode;
		init_completion(&w[i].done);
		task = kthread_run(kplay_worker_fn, &w[i], "kplay_w%d", i);
		if (IS_ERR(task)) {
			ret = PTR_ERR(task);
			break;
		}
		started++;
	}
	for (i = 0; i < started; i++)
		wait_for_completion(&w[i].done);
	return ret;
}

static int kplay_rcu_add(const char *name)
{
	/*
	 * TODO(you):
	 *   - reject an empty name with -EINVAL
	 *   - kmalloc a struct kplay_name with GFP_KERNEL. That may sleep,
	 *     so allocate before you take kplay_names_lock.
	 *   - strscpy() the name into the node
	 *   - under the spinlock, walk the list and return -EEXIST on a
	 *     duplicate, otherwise list_add_rcu()
	 *   - return 0
	 * list_for_each_entry() under the spinlock is fine for the
	 * duplicate check. Readers of the proc file use the RCU walk.
	 */
	return -EOPNOTSUPP;
}

static int kplay_rcu_del(const char *name)
{
	/*
	 * TODO(you):
	 *   - under kplay_names_lock, find the node and list_del_rcu() it
	 *   - unlock, then kfree_rcu(node, rcu)
	 *   - return -ENOENT if it is not there
	 * kfree() directly is a use-after-free against names_show().
	 */
	return -EOPNOTSUPP;
}

static int names_show(struct seq_file *m, void *v)
{
	/*
	 * TODO(you): rcu_read_lock(), list_for_each_entry_rcu() over
	 * kplay_names, seq_printf(m, "%s\n", node->name), rcu_read_unlock().
	 * One name per line, no extra text. Do not take the spinlock on
	 * the read side; that is the point of the RCU walk.
	 */
	return 0;
}

static void kplay_names_free(void)
{
	struct kplay_name *node, *tmp;

	/*
	 * proc and sysfs are already gone, so no new reader enters
	 * names_show(). synchronize_rcu() waits out a reader that was
	 * already inside the list. A plain kfree is then safe. The live
	 * delete path still has to use kfree_rcu().
	 */
	synchronize_rcu();
	spin_lock(&kplay_names_lock);
	list_for_each_entry_safe(node, tmp, &kplay_names, list) {
		list_del(&node->list);
		kfree(node);
	}
	spin_unlock(&kplay_names_lock);
}

static int lock_show(struct seq_file *m, void *v)
{
	seq_printf(m, "shared: %d\n", READ_ONCE(shared_counter));
	seq_printf(m, "atomic: %d\n", atomic_read(&atomic_counter));
	return 0;
}

static int copy_token(char *dst, size_t dstlen, const char *buf, size_t count)
{
	size_t n = count;

	if (n && buf[n - 1] == '\n')
		n--;
	if (n == 0 || n >= dstlen)
		return -EINVAL;
	memcpy(dst, buf, n);
	dst[n] = '\0';
	return 0;
}

static ssize_t iterations_show(struct kobject *kobj,
			       struct kobj_attribute *attr, char *buf)
{
	return sysfs_emit(buf, "%d\n", iterations);
}

static ssize_t iterations_store(struct kobject *kobj,
				struct kobj_attribute *attr,
				const char *buf, size_t count)
{
	int v, ret;

	ret = kstrtoint(buf, 0, &v);
	if (ret)
		return ret;
	if (v < 1 || v > 100000)
		return -EINVAL;
	iterations = v;
	return count;
}

static ssize_t run_store(struct kobject *kobj, struct kobj_attribute *attr,
			 const char *buf, size_t count)
{
	char cmd[16];
	int mode, ret;

	ret = copy_token(cmd, sizeof(cmd), buf, count);
	if (ret)
		return ret;
	if (!strcmp(cmd, "racy"))
		mode = 0;
	else if (!strcmp(cmd, "locked"))
		mode = 1;
	else if (!strcmp(cmd, "atomic"))
		mode = 2;
	else
		return -EINVAL;

	ret = kplay_run(mode, iterations);
	if (ret)
		return ret;
	return count;
}

static ssize_t rcu_add_store(struct kobject *kobj, struct kobj_attribute *attr,
			     const char *buf, size_t count)
{
	char name[KPLAY_NAME_LEN];
	int ret;

	ret = copy_token(name, sizeof(name), buf, count);
	if (ret)
		return ret;
	ret = kplay_rcu_add(name);
	if (ret)
		return ret;
	return count;
}

static ssize_t rcu_del_store(struct kobject *kobj, struct kobj_attribute *attr,
			     const char *buf, size_t count)
{
	char name[KPLAY_NAME_LEN];
	int ret;

	ret = copy_token(name, sizeof(name), buf, count);
	if (ret)
		return ret;
	ret = kplay_rcu_del(name);
	if (ret)
		return ret;
	return count;
}

static struct kobj_attribute iterations_attr =
	__ATTR(iterations, 0644, iterations_show, iterations_store);
static struct kobj_attribute run_attr = __ATTR(run, 0200, NULL, run_store);
static struct kobj_attribute rcu_add_attr =
	__ATTR(rcu_add, 0200, NULL, rcu_add_store);
static struct kobj_attribute rcu_del_attr =
	__ATTR(rcu_del, 0200, NULL, rcu_del_store);

static struct attribute *lock_attrs[] = {
	&iterations_attr.attr,
	&run_attr.attr,
	&rcu_add_attr.attr,
	&rcu_del_attr.attr,
	NULL,
};

static const struct attribute_group lock_group = {
	.attrs = lock_attrs,
};

static struct kobject *lock_kobj;

static int __init lock_kplay_init(void)
{
	int ret;

	if (!proc_create_single("kplay_lock", 0444, NULL, lock_show))
		return -ENOMEM;
	if (!proc_create_single("kplay_rcu", 0444, NULL, names_show)) {
		ret = -ENOMEM;
		goto err_lock_proc;
	}

	lock_kobj = kobject_create_and_add("kplay_lock", kernel_kobj);
	if (!lock_kobj) {
		ret = -ENOMEM;
		goto err_rcu_proc;
	}
	ret = sysfs_create_group(lock_kobj, &lock_group);
	if (ret)
		goto err_kobj;
	return 0;

err_kobj:
	kobject_put(lock_kobj);
err_rcu_proc:
	remove_proc_entry("kplay_rcu", NULL);
err_lock_proc:
	remove_proc_entry("kplay_lock", NULL);
	return ret;
}

static void __exit lock_kplay_exit(void)
{
	sysfs_remove_group(lock_kobj, &lock_group);
	kobject_put(lock_kobj);
	remove_proc_entry("kplay_rcu", NULL);
	remove_proc_entry("kplay_lock", NULL);
	kplay_names_free();
}

module_init(lock_kplay_init);
module_exit(lock_kplay_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Kernel playground student");
MODULE_DESCRIPTION("Exercise 05: races, mutexes, atomics, RCU");
MODULE_VERSION("0.1");
