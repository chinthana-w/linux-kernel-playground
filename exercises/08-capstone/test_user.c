// SPDX-License-Identifier: GPL-2.0
/* Acceptance program for the capstone device read and reset ioctl. */
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "kplay_vtemp.h"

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

static int read_generation(void)
{
	int gen = -1;
	FILE *f = fopen("/sys/kernel/kplay_vtemp/generation", "r");

	if (!f)
		fail("open generation");
	if (fscanf(f, "%d", &gen) != 1)
		fail("parse generation");
	fclose(f);
	return gen;
}

int main(void)
{
	char buf[64];
	int temp = 0;
	int gen;
	int delta;
	int matched = 0;
	ssize_t n;
	int fd;

	fd = open("/dev/kplay_vtemp", O_RDONLY);
	if (fd < 0)
		fail("open /dev/kplay_vtemp");

	n = read(fd, buf, sizeof(buf) - 1);
	if (n < 0)
		fail("read");
	expect(n > 0, "read returned bytes");
	buf[n] = '\0';
	expect(sscanf(buf, "temp_mC: %d", &temp) == 1, "temp_mC format");

	n = read(fd, buf, sizeof(buf) - 1);
	expect(n == 0, "second read is EOF");

	gen = read_generation();
	for (delta = -2; delta <= 2; delta++) {
		int g = gen + delta;

		if (g > 0 && temp == 20000 + (g % 1000))
			matched = 1;
	}
	expect(matched, "temperature matches 20000 + (generation % 1000)");

	if (ioctl(fd, KPLAY_VTEMP_IOC_RESET, 0) < 0)
		fail("reset ioctl");
	expect(read_generation() == 0, "generation is 0 after reset");

	close(fd);
	fd = open("/dev/kplay_vtemp", O_RDONLY);
	if (fd < 0)
		fail("reopen after reset");
	n = read(fd, buf, sizeof(buf) - 1);
	if (n < 0)
		fail("read after reset");
	buf[n] = '\0';
	temp = -1;
	expect(sscanf(buf, "temp_mC: %d", &temp) == 1 && temp == 0,
	       "temp_mC is 0 after reset");

	close(fd);
	printf("ok: capstone device acceptance passed\n");
	return 0;
}
