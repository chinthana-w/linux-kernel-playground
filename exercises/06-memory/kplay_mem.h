/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _KPLAY_MEM_H
#define _KPLAY_MEM_H

#ifdef __KERNEL__
#include <linux/ioctl.h>
#include <linux/types.h>
#else
#include <stdint.h>
#include <sys/ioctl.h>
typedef uint32_t __u32;
typedef uint64_t __u64;
#endif

/* kmalloc for this size and below; vmalloc above it. 8 MiB is the hard cap. */
#define KPLAY_KMALLOC_MAX	16384
#define KPLAY_MEM_MAX		(8u * 1024u * 1024u)
#define KPLAY_CACHE_SIZE	64

#define KPLAY_BACKEND_NONE	0
#define KPLAY_BACKEND_KMALLOC	1
#define KPLAY_BACKEND_VMALLOC	2

struct kplay_mem_xfer {
	__u64 ubuf;
	__u32 len;
	__u32 offset;
};

struct kplay_mem_info {
	__u32 size;
	__u32 backend;
	__u32 cache_busy;
	__u32 cache_size;
};

/* Ioctl numbers 10..18 belong to this exercise. Magic 'P' is shared. */
#define KPLAY_IOC_ALLOC		_IOW('P', 10, __u32)
#define KPLAY_IOC_FREE		_IO('P', 11)
#define KPLAY_IOC_WRITE		_IOW('P', 12, struct kplay_mem_xfer)
#define KPLAY_IOC_READ		_IOW('P', 13, struct kplay_mem_xfer)
#define KPLAY_IOC_INFO		_IOR('P', 14, struct kplay_mem_info)
#define KPLAY_IOC_CACHE_GET	_IO('P', 15)
#define KPLAY_IOC_CACHE_PUT	_IO('P', 16)
#define KPLAY_IOC_CACHE_WRITE	_IOW('P', 17, struct kplay_mem_xfer)
#define KPLAY_IOC_CACHE_READ	_IOW('P', 18, struct kplay_mem_xfer)

#endif
