// SPDX-License-Identifier: GPL-2.0
/*
 * Exercise 03: a proc file and two sysfs attributes.
 *
 * The kobject, the attribute group, and the proc entry are created for you.
 * note_show, note_store, enable_show, enable_store, and status_show are
 * placeholders. Sysfs show/store run in process context and already hold
 * a kernel buffer: do not copy_from_user on that path.
 */

#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/kobject.h>
#include <linux/module.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/string.h>
#include <linux/sysfs.h>

static char note_buf[128] = "TODO";
static int enabled;

static ssize_t note_show(struct kobject *kobj, struct kobj_attribute *attr,
			 char *buf)
{
	/*
	 * TODO(you): publish note_buf with sysfs_emit(), including one
	 * trailing newline. sysfs_emit() is the bounded helper for show
	 * methods; do not use sprintf() into buf.
	 */
	return sysfs_emit(buf, "TODO\n");
}

static ssize_t note_store(struct kobject *kobj, struct kobj_attribute *attr,
			  const char *buf, size_t count)
{
	/*
	 * TODO(you): copy buf into note_buf and strip one trailing newline.
	 * Reject a value that does not fit in note_buf with -EINVAL and
	 * leave the previous note in place. NUL-terminate.
	 *
	 * Return `count` on success, not the stripped length. A short
	 * return makes the sysfs core call store again with the rest.
	 * buf is a kernel pointer. copy_from_user() here is wrong.
	 */
	return count;
}

static ssize_t enable_show(struct kobject *kobj, struct kobj_attribute *attr,
			   char *buf)
{
	/* TODO(you): sysfs_emit "%d\n" of `enabled` (0 or 1). */
	return sysfs_emit(buf, "0\n");
}

static ssize_t enable_store(struct kobject *kobj, struct kobj_attribute *attr,
			    const char *buf, size_t count)
{
	/*
	 * TODO(you): kstrtouint() accepts an optional trailing newline.
	 * Allow only 0 and 1. Anything else, including the parser's
	 * error, is a negative errno. Store the value in `enabled`.
	 */
	return count;
}

static int status_show(struct seq_file *m, void *v)
{
	/*
	 * TODO(you): print exactly these two lines and nothing else:
	 *   enable: <0 or 1>
	 *   note: <note_buf>
	 * seq_printf() / seq_puts(). The acceptance test compares the
	 * whole file.
	 */
	seq_puts(m, "enable: 0\nnote: TODO\n");
	return 0;
}

static struct kobj_attribute note_attr = __ATTR(note, 0644, note_show,
						note_store);
static struct kobj_attribute enable_attr = __ATTR(enable, 0644, enable_show,
						  enable_store);

static struct attribute *kplay_attrs[] = {
	&note_attr.attr,
	&enable_attr.attr,
	NULL,
};

static const struct attribute_group kplay_group = {
	.attrs = kplay_attrs,
};

static struct kobject *kplay_kobj;

static int __init proc_kplay_init(void)
{
	int ret;

	/* Referenced so the buffers stay in the object even before you use them. */
	if (note_buf[0] == '\0')
		enabled = 0;

	kplay_kobj = kobject_create_and_add("kplay", kernel_kobj);
	if (!kplay_kobj)
		return -ENOMEM;

	ret = sysfs_create_group(kplay_kobj, &kplay_group);
	if (ret)
		goto err_kobj;

	if (!proc_create_single("kplay_status", 0444, NULL, status_show)) {
		ret = -ENOMEM;
		goto err_sysfs;
	}
	return 0;

err_sysfs:
	sysfs_remove_group(kplay_kobj, &kplay_group);
err_kobj:
	kobject_put(kplay_kobj);
	kplay_kobj = NULL;
	return ret;
}

static void __exit proc_kplay_exit(void)
{
	remove_proc_entry("kplay_status", NULL);
	sysfs_remove_group(kplay_kobj, &kplay_group);
	kobject_put(kplay_kobj);
}

module_init(proc_kplay_init);
module_exit(proc_kplay_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Kernel playground student");
MODULE_DESCRIPTION("Exercise 03: procfs and sysfs attributes");
MODULE_VERSION("0.1");
