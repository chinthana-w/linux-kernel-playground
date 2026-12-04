// SPDX-License-Identifier: GPL-2.0
/*
 * Lockdep specimen. Not built by default.
 *
 * Add `obj-m += abba_example.o` to the Makefile, boot a guest with
 * KPLAY_LOCKDEP=1, and insmod this in QEMU. Same-thread ABBA does not
 * deadlock; lockdep still reports the inverted order. Remove the obj-m
 * line again when you are done so the default build stays this file's
 * neighbor, dbg_kplay.o, only.
 *
 * Do not load this on a kernel you cannot reboot.
 */

#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/spinlock.h>

static DEFINE_SPINLOCK(lock_a);
static DEFINE_SPINLOCK(lock_b);

static void kplay_order_ab(void)
{
	spin_lock(&lock_a);
	spin_lock(&lock_b);
	spin_unlock(&lock_b);
	spin_unlock(&lock_a);
}

static void kplay_order_ba(void)
{
	spin_lock(&lock_b);
	spin_lock(&lock_a);
	spin_unlock(&lock_a);
	spin_unlock(&lock_b);
}

static int __init abba_init(void)
{
	kplay_order_ab();
	kplay_order_ba();
	pr_info("abba_example: if lockdep is on, a WARNING should be above\n");
	return 0;
}

static void __exit abba_exit(void)
{
}

module_init(abba_init);
module_exit(abba_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Kernel playground student");
MODULE_DESCRIPTION("Exercise 07: deliberate lock-order inversion");
MODULE_VERSION("0.1");
