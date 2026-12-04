// SPDX-License-Identifier: GPL-2.0
/*
 * Exercise 06: kmalloc, vmalloc, a slab cache, and copy_from_user.
 *
 * The misc device, the cache, and the ioctl switch are scaffold. Every
 * command returns -EOPNOTSUPP until you implement the helpers. Exit frees
 * whatever you left allocated, using state.backend to pick kfree or vfree.
 * Set backend only after the allocator succeeds, and clear the pointer
 * before you free, so a failure path cannot double-free.
 */

#include <linux/fs.h>
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/miscdevice.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/slab.h>
#include <linux/uaccess.h>
#include <linux/vmalloc.h>

#include "kplay_mem.h"

struct kplay_mem_state {
	void *buf;
	size_t size;
	u32 backend;
	struct kmem_cache *cache;
	void *cache_obj;
};

static struct kplay_mem_state state;
static DEFINE_MUTEX(mem_lock);

static void kplay_mem_release_buf(void)
{
	if (!state.buf)
		return;
	if (state.backend == KPLAY_BACKEND_VMALLOC)
		vfree(state.buf);
	else
		kfree(state.buf);
	state.buf = NULL;
	state.size = 0;
	state.backend = KPLAY_BACKEND_NONE;
}

static void kplay_mem_release_cache_obj(void)
{
	if (!state.cache_obj)
		return;
	kmem_cache_free(state.cache, state.cache_obj);
	state.cache_obj = NULL;
}

static long kplay_mem_alloc(unsigned long arg)
{
	/*
	 * TODO(you):
	 *   - copy a __u32 size from arg (copy_from_user / get_user)
	 *   - reject 0 and anything above KPLAY_MEM_MAX with -EINVAL
	 *   - if state.buf is already set, return -EBUSY
	 *   - size <= KPLAY_KMALLOC_MAX: kmalloc(size, GFP_KERNEL),
	 *     backend = KPLAY_BACKEND_KMALLOC
	 *   - otherwise vmalloc(size), backend = KPLAY_BACKEND_VMALLOC
	 *   - allocator failure: -ENOMEM, pointer stays NULL
	 *   - zero the buffer (memset / __GFP_ZERO; vmalloc has vzalloc)
	 *   - publish state.size and state.buf only after success
	 * GFP_KERNEL may sleep. This ioctl is process context, so that
	 * is allowed. GFP_ATOMIC is the wrong flag here.
	 * Hold mem_lock around the state update. Do not hold a spinlock
	 * across kmalloc(GFP_KERNEL) or copy_from_user().
	 */
	return -EOPNOTSUPP;
}

static long kplay_mem_free(void)
{
	/*
	 * TODO(you): if nothing is allocated, return -EINVAL.
	 * Otherwise release the buffer under mem_lock and return 0.
	 * kfree() on a vmalloc pointer is a bug. Use state.backend,
	 * or just call kplay_mem_release_buf() which already branches.
	 */
	return -EOPNOTSUPP;
}

static long kplay_mem_xfer(unsigned long arg, bool to_user)
{
	/*
	 * TODO(you): copy a struct kplay_mem_xfer from arg.
	 * Reject a missing buffer or a range that does not fit
	 * (offset + len overflows, or extends past state.size) with
	 * -EINVAL. Copy `len` bytes at `offset` with copy_to_user or
	 * copy_from_user. A bad ubuf is -EFAULT and must not change
	 * kernel memory on the write path if you copy into a bounce
	 * buffer first (or document that a short copy is -EFAULT and
	 * the slot may be torn; the test uses a fully bad pointer, so
	 * either policy passes as long as you return -EFAULT and do
	 * not oops).
	 * ubuf is a user virtual address stored in a __u64. Cast it to
	 * void __user *. Do not dereference it.
	 */
	return -EOPNOTSUPP;
}

static long kplay_mem_info(unsigned long arg)
{
	/*
	 * TODO(you): fill a struct kplay_mem_info and copy it to arg.
	 * size and backend describe the big buffer (backend is
	 * KPLAY_BACKEND_NONE when nothing is held). cache_busy is 1
	 * when state.cache_obj is set. cache_size is KPLAY_CACHE_SIZE.
	 */
	return -EOPNOTSUPP;
}

static long kplay_mem_cache_get(void)
{
	/*
	 * TODO(you): if state.cache_obj is set, return -EBUSY.
	 * Otherwise kmem_cache_alloc(state.cache, GFP_KERNEL), store it,
	 * zero KPLAY_CACHE_SIZE bytes, return 0. Allocation failure is
	 * -ENOMEM.
	 */
	return -EOPNOTSUPP;
}

static long kplay_mem_cache_put(void)
{
	/*
	 * TODO(you): if no object is held, return -EINVAL.
	 * kmem_cache_free() it, NULL the pointer, return 0.
	 */
	return -EOPNOTSUPP;
}

static long kplay_mem_cache_xfer(unsigned long arg, bool to_user)
{
	/*
	 * TODO(you): same shape as the big-buffer transfer, but the
	 * object is KPLAY_CACHE_SIZE bytes and offset+len must fit in
	 * that. -EINVAL if no object is held.
	 */
	return -EOPNOTSUPP;
}

static long kplay_mem_ioctl(struct file *filp, unsigned int cmd,
			    unsigned long arg)
{
	switch (cmd) {
	case KPLAY_IOC_ALLOC:
		return kplay_mem_alloc(arg);
	case KPLAY_IOC_FREE:
		return kplay_mem_free();
	case KPLAY_IOC_WRITE:
		return kplay_mem_xfer(arg, false);
	case KPLAY_IOC_READ:
		return kplay_mem_xfer(arg, true);
	case KPLAY_IOC_INFO:
		return kplay_mem_info(arg);
	case KPLAY_IOC_CACHE_GET:
		return kplay_mem_cache_get();
	case KPLAY_IOC_CACHE_PUT:
		return kplay_mem_cache_put();
	case KPLAY_IOC_CACHE_WRITE:
		return kplay_mem_cache_xfer(arg, false);
	case KPLAY_IOC_CACHE_READ:
		return kplay_mem_cache_xfer(arg, true);
	default:
		return -ENOTTY;
	}
}

static const struct file_operations kplay_mem_fops = {
	.owner		= THIS_MODULE,
	.unlocked_ioctl	= kplay_mem_ioctl,
};

static struct miscdevice kplay_mem_misc = {
	.minor	= MISC_DYNAMIC_MINOR,
	.name	= "kplay_mem",
	.fops	= &kplay_mem_fops,
	.mode	= 0666,
};

static int __init kplay_mem_init(void)
{
	int ret;

	state.cache = kmem_cache_create("kplay_mem", KPLAY_CACHE_SIZE, 0,
					SLAB_HWCACHE_ALIGN, NULL);
	if (!state.cache)
		return -ENOMEM;

	ret = misc_register(&kplay_mem_misc);
	if (ret) {
		kmem_cache_destroy(state.cache);
		state.cache = NULL;
		pr_err("kplay_mem: misc_register: %d\n", ret);
	}
	return ret;
}

static void __exit kplay_mem_exit(void)
{
	misc_deregister(&kplay_mem_misc);
	mutex_lock(&mem_lock);
	kplay_mem_release_buf();
	kplay_mem_release_cache_obj();
	mutex_unlock(&mem_lock);
	kmem_cache_destroy(state.cache);
}

module_init(kplay_mem_init);
module_exit(kplay_mem_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Kernel playground student");
MODULE_DESCRIPTION("Exercise 06: kmalloc, vmalloc, slab, copy_from_user");
MODULE_VERSION("0.1");
