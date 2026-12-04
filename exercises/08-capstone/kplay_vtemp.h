/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _KPLAY_VTEMP_H
#define _KPLAY_VTEMP_H

#ifdef __KERNEL__
#include <linux/ioctl.h>
#else
#include <sys/ioctl.h>
#endif

/* Ioctl number 20 belongs to the capstone. */
#define KPLAY_VTEMP_IOC_RESET	_IO('P', 20)

#endif
