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

## Building a real ISO

You'll need, on a Linux build host:

- A Linux kernel image (`vmlinuz`) — build one yourself or use a
  distro's, e.g. from a Gentoo/Alpine/LFS build.
- An initramfs with `openrc-init` and a minimal userland (busybox is the
  common choice) — not included here; this is the next real milestone
  for the project.
- `grub-mkrescue` and `xorriso` installed on the build host.

Then:

```sh
KERNEL_IMAGE=/path/to/vmlinuz \
INITRAMFS_IMAGE=/path/to/initramfs.img \
./build/build-iso.sh
```

## Roadmap / good next steps

1. **Initramfs builder** — script to assemble busybox + `openrc-init` +
   `de` into a minimal initramfs automatically.
2. **File manifests in `de`** — track exactly which files each package
   installed, so `de remove` can actually delete them (today it only
   removes the DB entry — noted honestly in the code).
3. **Dependency resolution** — `depends:` is currently informational only.
4. **Signed packages** — checksum/signature verification before install.
5. **CI** — GitHub Actions workflow to build `de` and lint the OpenRC
   service files on every push.

## License

MIT — see `LICENSE`.
