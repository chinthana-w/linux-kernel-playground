// SPDX-License-Identifier: GPL-2.0
/*
 * Exercise 02: misc character device with read, write, and ioctl.
 *
 * misc_register() and the file_operations table are scaffold. The three
 * methods return -EOPNOTSUPP until you fill them in, so the test fails
 * and the module still loads and unloads.
 */

#include <linux/fs.h>
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/miscdevice.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/uaccess.h>

#include "kplay_pipe.h"

static char pipe_buf[KPLAY_PIPE_MAX];
static size_t pipe_len;
static DEFINE_MUTEX(pipe_lock);

static ssize_t kplay_pipe_read(struct file *filp, char __user *ubuf,
			       size_t len, loff_t *ppos)
{
	/*
	 * TODO(you): copy the stored bytes to userspace, honoring *ppos.
	 *
	 * Return the number of bytes copied, 0 when *ppos is at or past
	 * pipe_len, or -EFAULT. cat(1) loops until a read returns 0, so
	 * ignoring *ppos hangs userspace.
	 *
	 * pipe_lock is a mutex. You may hold it across copy_to_user,
	 * because both can sleep. A spinlock would be illegal there.
	 * Snapshotting the slice under the lock and copying afterward
	 * is the other correct shape.
	 *
	 * Do not dereference ubuf. Use copy_to_user().
	 */
	return -EOPNOTSUPP;
}

static ssize_t kplay_pipe_write(struct file *filp, const char __user *ubuf,
				size_t len, loff_t *ppos)
{
	/*
	 * TODO(you): replace the stored message with exactly `len` bytes.
	 * This is a single slot, not an append-only file. Ignore *ppos.
	 *
	 * len == 0 clears the slot and returns 0.
	 * len > KPLAY_PIPE_MAX returns -EINVAL and keeps the old bytes.
	 * copy_from_user() failure returns -EFAULT and keeps the old bytes.
	 * Success returns len (the write() contract), not 0.
	 */
	return -EOPNOTSUPP;
}

static long kplay_pipe_ioctl(struct file *filp, unsigned int cmd,
			     unsigned long arg)
{
	/*
	 * TODO(you):
	 *   KPLAY_PIPE_IOC_CLEAR     set pipe_len to 0 and return 0
	 *   KPLAY_PIPE_IOC_GET_LEN   put_user() the length as a __u32
	 *   any other command        return -ENOTTY
	 *
	 * A bad user pointer is -EFAULT. Hold pipe_lock around the
	 * kernel-side state, not across a spin-incompatible path.
	 */
	return -EOPNOTSUPP;
}

static const struct file_operations kplay_pipe_fops = {
	.owner		= THIS_MODULE,
	.read		= kplay_pipe_read,
	.write		= kplay_pipe_write,
	.unlocked_ioctl	= kplay_pipe_ioctl,
};

static struct miscdevice kplay_pipe_misc = {
	.minor	= MISC_DYNAMIC_MINOR,
	.name	= "kplay_pipe",
	.fops	= &kplay_pipe_fops,
	.mode	= 0666,
};

static int __init kplay_pipe_init(void)
{
	int ret;

	pipe_len = 0;
	pipe_buf[0] = '\0';
	ret = misc_register(&kplay_pipe_misc);
	if (ret)
		pr_err("kplay_pipe: misc_register: %d\n", ret);
	return ret;
}

static void __exit kplay_pipe_exit(void)
{
	misc_deregister(&kplay_pipe_misc);
}

module_init(kplay_pipe_init);
module_exit(kplay_pipe_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Kernel playground student");
MODULE_DESCRIPTION("Exercise 02: misc device read, write, ioctl");
MODULE_VERSION("0.1");
