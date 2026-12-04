// SPDX-License-Identifier: GPL-2.0
/* Acceptance program for exercise 02. Not part of the solution. */
#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "kplay_pipe.h"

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

/*
 * A constant (void *)1 is a deliberate EFAULT at runtime. GCC 15's fortify
 * checks treat it as a compile-time write into a zero-sized object. Hide the
 * address so the check stays a runtime test.
 */
static void *fault_addr(void)
{
	uintptr_t addr = 1;

	__asm__ volatile("" : "+r"(addr));
	return (void *)addr;
}

int main(void)
{
	char buf[16];
	char big[KPLAY_PIPE_MAX + 1];
	__u32 len = 99;
	ssize_t n;
	int fd;

	fd = open("/dev/kplay_pipe", O_RDWR);
	if (fd < 0)
		fail("open /dev/kplay_pipe");

	if (write(fd, "hello", 5) != 5)
		fail("write hello");
	expect(1, "write hello");

	if (ioctl(fd, KPLAY_PIPE_IOC_GET_LEN, &len) < 0)
		fail("GET_LEN");
	expect(len == 5, "length is 5");

	n = read(fd, buf, 2);
	expect(n == 2 && memcmp(buf, "he", 2) == 0, "read honors ppos");
	n = read(fd, buf, sizeof(buf));
	expect(n == 3 && memcmp(buf, "llo", 3) == 0, "read remainder");
	n = read(fd, buf, sizeof(buf));
	expect(n == 0, "read at EOF returns 0");

	close(fd);
	fd = open("/dev/kplay_pipe", O_RDWR);
	if (fd < 0)
		fail("reopen");
	n = read(fd, buf, sizeof(buf));
	expect(n == 5 && memcmp(buf, "hello", 5) == 0, "reopen reads the slot");

	if (ioctl(fd, KPLAY_PIPE_IOC_CLEAR, 0) < 0)
		fail("CLEAR");
	if (ioctl(fd, KPLAY_PIPE_IOC_GET_LEN, &len) < 0)
		fail("GET_LEN after clear");
	expect(len == 0, "clear zeroes the length");

	if (write(fd, "ab", 2) != 2)
		fail("write ab");
	if (write(fd, "z", 1) != 1)
		fail("write z");
	close(fd);
	fd = open("/dev/kplay_pipe", O_RDWR);
	if (fd < 0)
		fail("reopen after replace");
	n = read(fd, buf, sizeof(buf));
	expect(n == 1 && buf[0] == 'z', "write replaces rather than appends");

	memset(big, 'A', sizeof(big));
	errno = 0;
	n = write(fd, big, sizeof(big));
	expect(n < 0 && errno == EINVAL, "oversize write returns EINVAL");
	if (ioctl(fd, KPLAY_PIPE_IOC_GET_LEN, &len) < 0)
		fail("GET_LEN after oversize");
	expect(len == 1, "rejected write does not clobber");

	close(fd);
	fd = open("/dev/kplay_pipe", O_RDONLY);
	if (fd < 0)
		fail("reopen for fault");
	errno = 0;
	n = read(fd, fault_addr(), 1);
	expect(n < 0 && errno == EFAULT, "bad read pointer returns EFAULT");

	close(fd);
	printf("ok: chardev acceptance passed\n");
	return 0;
}
