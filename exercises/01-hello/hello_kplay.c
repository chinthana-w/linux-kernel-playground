// SPDX-License-Identifier: GPL-2.0
/*
 * Exercise 01: a loadable module, parameters, and printk.
 *
 * The parameter declarations are scaffold so the file compiles and so you
 * can see module_param. The messages the acceptance test looks for are not
 * implemented yet. That is the TODO(you) work.
 */

#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/moduleparam.h>

static char *greeting = "world";
module_param(greeting, charp, 0444);
MODULE_PARM_DESC(greeting, "Who to greet (default: world)");

static int repeat = 1;
module_param(repeat, int, 0644);
MODULE_PARM_DESC(repeat, "How many times to print the greeting (1..10)");

static int __init hello_kplay_init(void)
{
	/*
	 * TODO(you): if repeat is outside 1..10, pr_err exactly
	 * "kplay: repeat out of range\n" and return -EINVAL. Print nothing
	 * else in that case.
	 *
	 * Otherwise pr_info exactly "kplay: hello, <greeting>\n" `repeat`
	 * times. One line per print. Do not define pr_fmt().
	 *
	 * Delete the placeholder once the real line exists. The test fails
	 * while the placeholder is what dmesg shows.
	 */
	pr_info("kplay: skeleton loaded (TODO)\n");
	return 0;
}

static void __exit hello_kplay_exit(void)
{
	/*
	 * TODO(you): pr_info exactly "kplay: goodbye\n".
	 * Delete the placeholder.
	 */
	pr_info("kplay: skeleton unloaded (TODO)\n");
}

module_init(hello_kplay_init);
module_exit(hello_kplay_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Kernel playground student");
MODULE_DESCRIPTION("Exercise 01: hello module, parameters, printk");
MODULE_VERSION("0.1");
