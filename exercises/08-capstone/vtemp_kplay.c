// SPDX-License-Identifier: GPL-2.0
/*
 * Exercise 08: a tiny virtual temperature sensor.
 *
 * This is the capstone. The pieces are the ones from the earlier labs:
 * a misc device, sysfs, a proc file, a kthread, a mutex, and an ioctl.
 * The contract the test checks is deliberately mechanical so you can
 * tell a wrong formula from a wrong lifetime:
 *
 *   generation starts at 0 and each sample does atomic_inc_return()
 *   temp_mC = 20000 + (generation % 1000)
 *   the device read returns "temp_mC: <latest>\n" and honors *ppos
 *   /proc/kplay_vtemp lists every stored sample, oldest first:
 *       gen=<u64> temp_mC=<s32>
 *   the ring holds KPLAY_VTEMP_RING samples
 *   KPLAY_VTEMP_IOC_RESET stops the thread, zeroes the ring, and sets
 *   generation back to 0
 *
 * sampling_ms is already a working sysfs attribute. Copy its shape
 * when you need a parser; do not copy it instead of writing the thread.
 */

#include <linux/atomic.h>
#include <linux/delay.h>
#include <linux/fs.h>
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/kobject.h>
#include <linux/kthread.h>
#include <linux/miscdevice.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/sysfs.h>
#include <linux/uaccess.h>

#include "kplay_vtemp.h"

#define KPLAY_VTEMP_RING 16

struct kplay_sample {
	u64 gen;
	s32 temp_mC;
};

static struct kplay_sample ring[KPLAY_VTEMP_RING];
static unsigned int ring_head;
static unsigned int ring_count;
static s32 latest_temp;
static atomic_t generation = ATOMIC_INIT(0);
static unsigned int sampling_ms = 200;
static struct task_struct *sample_task;
static DEFINE_MUTEX(vtemp_lock);

static int vtemp_thread(void *data)
{
	while (!kthread_should_stop()) {
		/*
		 * TODO(you): take one sample.
		 *   gen = atomic_inc_return(&generation);
		 *   temp = 20000 + (gen % 1000);
		 * Under vtemp_lock, set latest_temp and push {gen, temp}
		 * into the ring at ring_head, then advance ring_head and
		 * bump ring_count up to KPLAY_VTEMP_RING.
		 * Drop the lock before sleeping.
		 * msleep_interruptible(sampling_ms) returns non-zero when
		 * kthread_stop() wakes you. Loop back to the while test.
		 */
		if (msleep_interruptible(sampling_ms))
			break;
	}
	return 0;
}

static int kplay_vtemp_stop(void)
{
	if (!sample_task)
		return 0;
	kthread_stop(sample_task);
	sample_task = NULL;
	return 0;
}

static int kplay_vtemp_start(void)
{
	/*
	 * TODO(you): if sample_task is set, return -EBUSY.
	 * kthread_run(vtemp_thread, NULL, "kplay_vtemp"), store the
	 * pointer in sample_task, return 0. On IS_ERR, return PTR_ERR
	 * and leave sample_task NULL.
	 *
	 * Exit calls kplay_vtemp_stop(). A thread that is not in
	 * sample_task survives rmmod and runs unmapped code.
	 */
	if (0)
		sample_task = kthread_run(vtemp_thread, NULL, "kplay_vtemp");
	return -EOPNOTSUPP;
}

static ssize_t vtemp_read(struct file *filp, char __user *ubuf, size_t len,
			  loff_t *ppos)
{
	/*
	 * TODO(you): snprintf "temp_mC: %d\n" from latest_temp into a
	 * kernel buffer. Honor *ppos (simple_read_from_buffer() is
	 * allowed here if you want to see the helper; writing the
	 * ppos arithmetic yourself is the better rep). copy_to_user
	 * failure is -EFAULT. A second read on the same fd returns 0.
	 * Read latest_temp under vtemp_lock; do not sleep there if you
	 * also teach yourself the spinlock version, but the scaffold
	 * lock is a mutex, so holding it across copy_to_user is legal.
	 */
	return -EOPNOTSUPP;
}

static long vtemp_ioctl(struct file *filp, unsigned int cmd, unsigned long arg)
{
	/*
	 * TODO(you): on KPLAY_VTEMP_IOC_RESET, stop the thread, then under
	 * vtemp_lock clear the ring (ring_head, ring_count, latest_temp)
	 * and atomic_set(&generation, 0). Return 0.
	 * Any other command returns -ENOTTY.
	 * Reset leaves the sampler stopped. generation stays 0 until
	 * userspace writes enable again.
	 */
	return -EOPNOTSUPP;
}

static int history_show(struct seq_file *m, void *v)
{
	/*
	 * TODO(you): under vtemp_lock, walk the valid samples from oldest
	 * to newest. One line each:
	 *   gen=<u64> temp_mC=<s32>
	 * ring_head is the next write index. ring_count is how many
	 * entries are valid, capped at KPLAY_VTEMP_RING. When the ring
	 * is full, the oldest entry is at ring_head.
	 */
	return 0;
}

static ssize_t generation_show(struct kobject *kobj,
			       struct kobj_attribute *attr, char *buf)
{
	return sysfs_emit(buf, "%d\n", atomic_read(&generation));
}

static ssize_t sampling_ms_show(struct kobject *kobj,
				struct kobj_attribute *attr, char *buf)
{
	return sysfs_emit(buf, "%u\n", sampling_ms);
}

static ssize_t sampling_ms_store(struct kobject *kobj,
				 struct kobj_attribute *attr,
				 const char *buf, size_t count)
{
	unsigned int v;
	int ret;

	ret = kstrtouint(buf, 0, &v);
	if (ret)
		return ret;
	if (v < 10 || v > 5000)
		return -EINVAL;
	sampling_ms = v;
	return count;
}

static ssize_t enable_store(struct kobject *kobj, struct kobj_attribute *attr,
			    const char *buf, size_t count)
{
	unsigned int v;
	int ret;

	ret = kstrtouint(buf, 0, &v);
	if (ret)
		return ret;
	if (v > 1)
		return -EINVAL;
	if (v)
		ret = kplay_vtemp_start();
	else
		ret = kplay_vtemp_stop();
	if (ret)
		return ret;
	return count;
}

static struct kobj_attribute generation_attr =
	__ATTR_RO(generation);
static struct kobj_attribute sampling_attr =
	__ATTR(sampling_ms, 0644, sampling_ms_show, sampling_ms_store);
static struct kobj_attribute enable_attr =
	__ATTR(enable, 0200, NULL, enable_store);

static struct attribute *vtemp_attrs[] = {
	&generation_attr.attr,
	&sampling_attr.attr,
	&enable_attr.attr,
	NULL,
};

static const struct attribute_group vtemp_group = {
	.attrs = vtemp_attrs,
};

static const struct file_operations vtemp_fops = {
	.owner		= THIS_MODULE,
	.read		= vtemp_read,
	.unlocked_ioctl	= vtemp_ioctl,
};

static struct miscdevice vtemp_misc = {
	.minor	= MISC_DYNAMIC_MINOR,
	.name	= "kplay_vtemp",
	.fops	= &vtemp_fops,
	.mode	= 0444,
};

static struct kobject *vtemp_kobj;

static int __init vtemp_init(void)
{
	int ret;

	ring_head = 0;
	ring_count = 0;
	latest_temp = 0;
	ring[0].gen = 0;
	ring[0].temp_mC = 0;

	ret = misc_register(&vtemp_misc);
	if (ret)
		return ret;

	if (!proc_create_single("kplay_vtemp", 0444, NULL, history_show)) {
		ret = -ENOMEM;
		goto err_misc;
	}

	vtemp_kobj = kobject_create_and_add("kplay_vtemp", kernel_kobj);
	if (!vtemp_kobj) {
		ret = -ENOMEM;
		goto err_proc;
	}
	ret = sysfs_create_group(vtemp_kobj, &vtemp_group);
	if (ret)
		goto err_kobj;
	return 0;

err_kobj:
	kobject_put(vtemp_kobj);
err_proc:
	remove_proc_entry("kplay_vtemp", NULL);
err_misc:
	misc_deregister(&vtemp_misc);
	return ret;
}

static void __exit vtemp_exit(void)
{
	kplay_vtemp_stop();
	sysfs_remove_group(vtemp_kobj, &vtemp_group);
	kobject_put(vtemp_kobj);
	remove_proc_entry("kplay_vtemp", NULL);
	misc_deregister(&vtemp_misc);
}

module_init(vtemp_init);
module_exit(vtemp_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Kernel playground student");
MODULE_DESCRIPTION("Exercise 08: virtual temperature sensor");
MODULE_VERSION("0.1");
