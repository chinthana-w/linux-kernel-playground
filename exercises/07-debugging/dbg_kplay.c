// SPDX-License-Identifier: GPL-2.0
/*
 * Exercise 07: dynamic debug, plus an opt-in KASAN bug.
 *
 * Writing "ping" calls kplay_on_ping(). That is the automated test.
 * Writing "oob" calls kplay_deliberate_oob(). Do that only in the
 * playground QEMU guest, and only after you have booted a KASAN kernel.
 * It is a real out-of-bounds store.
 */

#include <linux/debugfs.h>
#include <linux/fs.h>
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/slab.h>
#include <linux/string.h>
#include <linux/uaccess.h>

static struct dentry *dbg_dir;

static void kplay_on_ping(void)
{
	/*
	 * TODO(you): pr_debug("kplay_dbg: event id=%d\n", 1);
	 *
	 * pr_debug is a no-op unless the callsite is enabled. The test
	 * writes "module dbg_kplay +p" to dynamic_debug/control. Do not
	 * switch this to pr_info; the point is the dynamic-debug path.
	 */
}

static noinline size_t kplay_oob_index(void)
{
	return 16;
}

static void kplay_deliberate_oob(void)
{
	char *buf;

	buf = kmalloc(16, GFP_KERNEL);
	if (!buf)
		return;
	/*
	 * TODO(you): after you have saved the KASAN report, change this
	 * so the store stays inside the 16-byte object. Leave the bug in
	 * place until you have seen the report. The index comes from
	 * another function so the compiler does not delete the store.
	 */
	buf[kplay_oob_index()] = 'X';
	kfree(buf);
}

static ssize_t trigger_write(struct file *filp, const char __user *ubuf,
			     size_t len, loff_t *ppos)
{
	char cmd[32];
	size_t n;

	if (!len)
		return -EINVAL;
	n = min_t(size_t, len, sizeof(cmd) - 1);
	if (copy_from_user(cmd, ubuf, n))
		return -EFAULT;
	cmd[n] = '\0';
	if (cmd[n - 1] == '\n')
		cmd[n - 1] = '\0';

	if (!strcmp(cmd, "ping")) {
		kplay_on_ping();
		return len;
	}
	if (!strcmp(cmd, "oob")) {
		kplay_deliberate_oob();
		return len;
	}
	return -EINVAL;
}

static const struct file_operations trigger_fops = {
	.owner	= THIS_MODULE,
	.write	= trigger_write,
};

static int __init dbg_kplay_init(void)
{
	dbg_dir = debugfs_create_dir("kplay_dbg", NULL);
	debugfs_create_file("trigger", 0200, dbg_dir, NULL, &trigger_fops);
	pr_info("kplay_dbg: trigger at /sys/kernel/debug/kplay_dbg/trigger\n");
	return 0;
}

static void __exit dbg_kplay_exit(void)
{
	if (!IS_ERR_OR_NULL(dbg_dir))
		debugfs_remove(dbg_dir);
}

module_init(dbg_kplay_init);
module_exit(dbg_kplay_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Kernel playground student");
MODULE_DESCRIPTION("Exercise 07: dynamic debug and an opt-in KASAN bug");
MODULE_VERSION("0.1");
