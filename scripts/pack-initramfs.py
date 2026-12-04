#!/usr/bin/env python3
"""Pack a directory into a newc cpio archive on stdout.

Device nodes are written into the archive directly. Creating them with
mknod needs CAP_MKNOD, which a normal container does not have, and the
kernel still wants /dev/console inside the initramfs before devtmpfs exists.
"""

import os
import stat
import sys
import time

DEVICES = (
    ("dev/console", 0o600, 5, 1),
    ("dev/null", 0o666, 1, 3),
    ("dev/tty", 0o666, 5, 0),
    ("dev/ttyS0", 0o666, 4, 64),
)


def pad(n):
    return (4 - (n % 4)) % 4


class Archive:
    def __init__(self, out):
        self.out = out
        self.ino = 1
        self.seen = set()

    def emit(self, name, mode, data=b"", rmajor=0, rminor=0, nlink=1, mtime=0):
        if name in self.seen:
            return
        self.seen.add(name)
        name_b = name.encode("utf-8") + b"\0"
        header = (
            "070701"
            f"{self.ino:08X}{mode:08X}{0:08X}{0:08X}{nlink:08X}"
            f"{mtime & 0xFFFFFFFF:08X}{len(data):08X}"
            f"{0:08X}{0:08X}{rmajor:08X}{rminor:08X}"
            f"{len(name_b):08X}{0:08X}"
        ).encode("ascii")
        self.ino += 1
        blob = header + name_b
        self.out.write(blob)
        self.out.write(b"\0" * pad(len(blob)))
        self.out.write(data)
        self.out.write(b"\0" * pad(len(data)))


def main():
    if len(sys.argv) != 2:
        sys.exit("usage: pack-initramfs.py STAGE_DIR")
    root = sys.argv[1]
    out = sys.stdout.buffer
    arc = Archive(out)
    now = int(time.time())
    arc.emit(".", stat.S_IFDIR | 0o755, nlink=2, mtime=now)

    for dirpath, dirnames, filenames in os.walk(root, followlinks=False):
        rel_dir = os.path.relpath(dirpath, root)
        if rel_dir != ".":
            arc.emit(rel_dir, stat.S_IFDIR | 0o755, nlink=2, mtime=now)
        # Do not walk through symlinks that happen to point at directories.
        dirnames[:] = [
            d for d in dirnames
            if not os.path.islink(os.path.join(dirpath, d))
        ]
        names = sorted(dirnames) + sorted(filenames)
        # Symlinks-to-dir were removed from dirnames; emit them as links.
        for name in sorted(os.listdir(dirpath)):
            path = os.path.join(dirpath, name)
            if os.path.islink(path) and name not in names:
                names.append(name)
        for name in names:
            path = os.path.join(dirpath, name)
            rel = name if rel_dir == "." else rel_dir + "/" + name
            st = os.lstat(path)
            if stat.S_ISLNK(st.st_mode):
                target = os.readlink(path).encode("utf-8")
                arc.emit(rel, stat.S_IFLNK | 0o777, target, mtime=int(st.st_mtime))
            elif stat.S_ISREG(st.st_mode):
                with open(path, "rb") as fh:
                    data = fh.read()
                mode = stat.S_IFREG | (st.st_mode & 0o777)
                arc.emit(rel, mode, data, nlink=max(st.st_nlink, 1),
                         mtime=int(st.st_mtime))
            elif stat.S_ISDIR(st.st_mode):
                continue
            elif stat.S_ISCHR(st.st_mode):
                mode = stat.S_IFCHR | (st.st_mode & 0o777)
                arc.emit(rel, mode, rmajor=os.major(st.st_rdev),
                         rminor=os.minor(st.st_rdev), mtime=int(st.st_mtime))
            else:
                sys.exit(f"pack-initramfs: unsupported file type: {rel}")

    for name, mode, major, minor in DEVICES:
        arc.emit(name, stat.S_IFCHR | mode, rmajor=major, rminor=minor, mtime=now)

    arc.emit("TRAILER!!!", 0, mtime=0)


if __name__ == "__main__":
    main()
