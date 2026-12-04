// SPDX-License-Identifier: GPL-2.0
/* Acceptance program for exercise 06. Not part of the solution. */
#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "kplay_mem.h"

static int fd;

static void fail(const char *what)
{
	fprintf(stderr, "FAIL: %s: %s\n", what, strerror(errno));
	exit(1);
}

static void expect(int cond, const char *what)
{
	if (!cond) {
		fprintf(stderr, "FAIL: %s\n", what);
		exit(1);
	}
	printf("ok: %s\n", what);
}

static void must_ioctl(unsigned long req, void *arg, const char *what)
{
	if (ioctl(fd, req, arg) < 0)
		fail(what);
	printf("ok: %s\n", what);
}

static void expect_fail(unsigned long req, void *arg, int err, const char *what)
{
	errno = 0;
	if (ioctl(fd, req, arg) >= 0 || errno != err) {
		fprintf(stderr, "FAIL: %s (errno=%d)\n", what, errno);
		exit(1);
	}
	printf("ok: %s\n", what);
}

static void roundtrip(const char *label, __u32 offset, const char *pat, __u32 n,
		      unsigned long write_req, unsigned long read_req)
{
	struct kplay_mem_xfer xfer;
	char *got;
	char *src;

	src = malloc(n);
	got = malloc(n);
	if (!src || !got)
		fail("malloc");
	memset(src, pat[0], n);
	if (n > 3)
		memcpy(src, pat, 3);
	memset(got, 0, n);

	memset(&xfer, 0, sizeof(xfer));
	xfer.ubuf = (uintptr_t)src;
	xfer.len = n;
	xfer.offset = offset;
	must_ioctl(write_req, &xfer, label);

	xfer.ubuf = (uintptr_t)got;
	must_ioctl(read_req, &xfer, label);
	expect(memcmp(src, got, n) == 0, label);
	free(src);
	free(got);
}

int main(void)
{
	struct kplay_mem_info info;
	struct kplay_mem_xfer bad;
	__u32 size;

	fd = open("/dev/kplay_mem", O_RDWR);
	if (fd < 0)
		fail("open /dev/kplay_mem");

	size = 128;
	must_ioctl(KPLAY_IOC_ALLOC, &size, "alloc 128");
	memset(&info, 0, sizeof(info));
	must_ioctl(KPLAY_IOC_INFO, &info, "info after kmalloc");
	expect(info.backend == KPLAY_BACKEND_KMALLOC, "backend kmalloc");
	expect(info.size == 128, "size 128");
	expect(info.cache_size == KPLAY_CACHE_SIZE, "cache size reported");

	roundtrip("kmalloc roundtrip", 0, "ABC", 128,
		  KPLAY_IOC_WRITE, KPLAY_IOC_READ);

	memset(&bad, 0, sizeof(bad));
	bad.ubuf = 1;
	bad.len = 4;
	bad.offset = 0;
	expect_fail(KPLAY_IOC_WRITE, &bad, EFAULT, "bad user pointer");

	size = 64;
	expect_fail(KPLAY_IOC_ALLOC, &size, EBUSY, "alloc while held");

	must_ioctl(KPLAY_IOC_FREE, NULL, "free kmalloc");
	expect_fail(KPLAY_IOC_FREE, NULL, EINVAL, "double free");
	expect_fail(KPLAY_IOC_READ, &bad, EINVAL, "read after free");

	size = 200000;
	must_ioctl(KPLAY_IOC_ALLOC, &size, "alloc 200000");
	must_ioctl(KPLAY_IOC_INFO, &info, "info after vmalloc");
	expect(info.backend == KPLAY_BACKEND_VMALLOC, "backend vmalloc");
	expect(info.size == 200000, "size 200000");
	roundtrip("vmalloc roundtrip", 100, "XYZ", 64,
		  KPLAY_IOC_WRITE, KPLAY_IOC_READ);
	must_ioctl(KPLAY_IOC_FREE, NULL, "free vmalloc");

	size = 0;
	expect_fail(KPLAY_IOC_ALLOC, &size, EINVAL, "alloc 0");

	must_ioctl(KPLAY_IOC_CACHE_GET, NULL, "cache get");
	must_ioctl(KPLAY_IOC_INFO, &info, "info with cache object");
	expect(info.cache_busy == 1, "cache busy");
	expect_fail(KPLAY_IOC_CACHE_GET, NULL, EBUSY, "second cache get");
	roundtrip("slab roundtrip", 0, "slab", KPLAY_CACHE_SIZE,
		  KPLAY_IOC_CACHE_WRITE, KPLAY_IOC_CACHE_READ);
	must_ioctl(KPLAY_IOC_CACHE_PUT, NULL, "cache put");
	expect_fail(KPLAY_IOC_CACHE_PUT, NULL, EINVAL, "double cache put");

	close(fd);
	printf("ok: memory acceptance passed\n");
	return 0;
}
