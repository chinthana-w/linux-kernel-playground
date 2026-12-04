# Toolchain image for the playground. This shares the host kernel if you run
# it as a container, so do not insmod here. Build the guest kernel and test
# inside QEMU. See docs/dev-environment.md.
FROM ubuntu:24.04

ENV DEBIAN_FRONTEND=noninteractive

RUN apt-get update && apt-get install -y --no-install-recommends \
	build-essential \
	gcc \
	make \
	flex \
	bison \
	bc \
	libssl-dev \
	libelf-dev \
	libncurses-dev \
	qemu-system-x86 \
	busybox-static \
	cpio \
	gzip \
	xz-utils \
	curl \
	ca-certificates \
	git \
	python3 \
	perl \
	kmod \
	gdb \
	musl-tools \
	file \
	rsync \
	ccache \
	sparse \
	linux-headers-generic \
	&& rm -rf /var/lib/apt/lists/*

WORKDIR /workspace
CMD ["/bin/bash"]
