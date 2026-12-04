# Sending a first kernel patch

Exercise 08 ends here. The virtual sensor stays in this repository. A first mail to a maintainer is a small fix to code that is already in the kernel tree.

Read this once before you generate the patch, and again after, with the patch file open.

## What a maintainer reads

The subject is one imperative line, about 70 characters, with a prefix (`char:`, `docs:`, `kbuild:`). The body says what is wrong and why the change is the fix, not a restatement of the diff. `Signed-off-by: Your Name <you@example.com>` is the [Developer's Certificate of Origin](https://docs.kernel.org/process/submitting-patches.html#sign-your-work-the-developer-s-certificate-of-origin). `git commit -s` adds it. Do not sign off work you cannot legally submit.

## Commands, against the kernel tree you already built

```sh
KSRC=$(readlink -f build/kbuild/source 2>/dev/null || echo build/linux-$(cat kernel/VERSION))
cd "$KSRC"

# Mechanical style. Fix what it reports when the report is right.
scripts/checkpatch.pl --file /path/to/your/changed/file.c

# Who would receive a patch to an existing file. Do not mail them as practice.
scripts/get_maintainer.pl -f drivers/char/mem.c

# One commit, then the file a maintainer would see.
git commit -s
git format-patch -1 -o /tmp/patches
less /tmp/patches/*.patch
```

`checkpatch.pl` on the lab modules is useful practice and is also what CI runs, as a non-blocking job. Clean it up. A warning you disagree with can stay if you can say why; "the tool was noisy" is not a reason.

On a tree that is not a git checkout (a tarball), `git format-patch` has nothing to format. Clone the stable tree, or `git init` inside a throwaway copy and make the commit there. Do not `git init` inside this playground's own kernel build directory and then forget it.

## Where a first patch comes from

[KernelNewbies: FirstKernelPatch](https://kernelnewbies.org/KernelFirstPatch) is the orientation. The useful targets are bugs you can reproduce or warnings you understand: a real logic error, a missing error check, a doc that describes an API that no longer exists.

Drive-by typo patches and checkpatch cleanups of code you do not understand are how people get ignored. Staging drivers used to be the suggested sandbox; many of those drivers are gone. Prefer a bug you can explain in the commit message over a file that merely looks untidy.

Do not send:

- any module from `exercises/`
- a patch you have not built
- a patch you have not run `checkpatch.pl` on
- mail to a maintainer list as a test of `git send-email`

## If you do send one later

`scripts/get_maintainer.pl` prints the maintainers and the lists. The [submitting patches](https://docs.kernel.org/process/submitting-patches.html) document is the procedure: plain text, no HTML, reply-to-all on review, a new version (`v2`) when you change the diff. Introduce yourself in one line if it is your first mail. Then stop talking and read the replies.

[lore.kernel.org](https://lore.kernel.org/) is where the thread lives afterwards. Search it before you send, in case the same fix is already under discussion.

## Checklist

- [ ] The diff is against current mainline or the right stable tree, not against a random vendor fork.
- [ ] `checkpatch.pl` is clean, or every remaining warning is intentional.
- [ ] The commit message has a subsystem prefix, a reason, and `Signed-off-by`.
- [ ] `git format-patch -1` output is what you expect, including no stray files.
- [ ] You know the names `get_maintainer.pl` printed, and you are not sending this lab upstream.
