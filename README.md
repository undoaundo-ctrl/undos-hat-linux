# Undo's Hat Linux

A custom Linux distribution scaffold: **GRUB** bootloader, **OpenRC** init
system, and **De** — a small C++ package manager — built from scratch for
this project.

## Honest scope note

A full custom *kernel* (competing with Linux itself) plus a full init
system plus a bootloader plus a package manager is a multi-year effort for
a team, not something any single session can produce. OpenRC in particular
is designed to run **on top of** an existing kernel (normally Linux) — it
isn't something you pair with a from-scratch toy kernel.

So this project takes the approach real hobby distros take (Gentoo, Alpine,
Linux From Scratch): use the real Linux kernel, and build your own
identity on top of it. That's what's here:

- **`pkgmgr/de.cpp`** — a working, tested C++17 package manager (`de`).
  Builds with `make` in `pkgmgr/`. Supports `install`, `remove`, `list`,
  `search`, `info`, `update` against a simple tarball+metadata repo.
- **`openrc/`** — example OpenRC service (`init.d/hello`) and its config
  (`conf.d/hello`), showing the pattern for adding real services.
- **`boot/grub/grub.cfg`** — GRUB menu config for booting the system.
- **`build/build-iso.sh`** — the real assembly script for turning a kernel
  image + initramfs + this repo's files into a bootable ISO via
  `grub-mkrescue`.
- **`repo/packages/`** — an example package (`hello-1.0`) used to
  demonstrate `de` end-to-end.

## Quick start: try the package manager

```sh
cd pkgmgr
make
export DE_REPO=../repo/packages
export DE_ROOT=/tmp/uhl-root
export DE_DB=/tmp/uhl-root/installed.db

./de search hello
./de install hello
./de list
/tmp/uhl-root/usr/bin/hello
./de remove hello
```

## Live-boot test (fastest path)

This is the quickest way to actually boot Undo's Hat Linux — no ISO, no
GRUB, just kernel + initramfs straight into QEMU. Run this on a real
Linux machine (not a container) with network access:

```sh
# 1. Install what's needed (Debian/Ubuntu shown; adjust for your distro)
sudo apt install busybox-static qemu-system-x86 g++

# 2. Build the initramfs (uses your host's own busybox + de + service files)
./build/build-initramfs.sh

# 3. Boot it with your host's own real Linux kernel — no custom kernel build needed
sudo chmod +r /boot/vmlinuz-$(uname -r)  # only if not already world-readable
qemu-system-x86_64 \
  -kernel /boot/vmlinuz-$(uname -r) \
  -initrd initramfs.img \
  -append "console=ttyS0" -nographic -m 512
```

You'll land in a live busybox shell with `de` on the `PATH` and the example
`hello` package already in the repo — try `de search hello`, `de install
hello`, `de list`. Exit QEMU with `Ctrl-A` then `X`.

This uses **the real Linux kernel already on your machine** — that's the
"just use the Linux kernel" approach this project follows (see the scope
note above). No custom kernel build required.

## Building a full ISO (GRUB + bootloader)

Once the live-boot test above works, wrap it into a bootable ISO:

```sh
KERNEL_IMAGE=/boot/vmlinuz-$(uname -r) \
INITRAMFS_IMAGE=./initramfs.img \
./build/build-iso.sh
```

Needs `grub-mkrescue` and `xorriso` on the build host (`sudo apt install
grub-pc-bin grub-common xorriso`). Test the resulting ISO the same way:

```sh
qemu-system-x86_64 -cdrom undos-hat-linux.iso -m 512
```

## Roadmap / good next steps

1. **Real OpenRC as PID 1** — `build/build-initramfs.sh` currently boots
   to a busybox shell (proves the pipeline works end to end). Swapping in
   actual `openrc-init` is documented at the bottom of that script.
2. **File manifests in `de`** - track exactly which files each package
   installed, so `de remove` can actually delete them (today it only
   removes the DB entry — noted honestly in the code).
3. **Dependency resolution** — `depends:` is currently informational only.
4. **Signed packages** — checksum/signature verification before install.
5. **CI** — GitHub Actions workflow to build `de` and lint the OpenRC
   service files on every push.

## License

MIT — see `LICENSE`.
