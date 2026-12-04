/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _KPLAY_PIPE_H
#define _KPLAY_PIPE_H

#ifdef __KERNEL__
#include <linux/ioctl.h>
#include <linux/types.h>
#else
#include <stdint.h>
#include <sys/ioctl.h>
typedef uint32_t __u32;
#endif

#define KPLAY_PIPE_MAX 4096

/*
 * 'P' is the playground ioctl magic. Numbers 1 and 2 belong to this exercise.
 * A real driver picks a magic that does not collide with other drivers on the
 * same system; see Documentation/userspace-api/ioctl/ioctl-number.rst.
 */
#define KPLAY_PIPE_IOC_CLEAR	_IO('P', 1)
#define KPLAY_PIPE_IOC_GET_LEN	_IOR('P', 2, __u32)

#endif
