#!/usr/bin/env bash
# build-iso.sh — assembles an Undo's Hat Linux ISO
#
# This script documents (and performs) the real steps needed to turn this
# repo into a bootable image. It assumes a Linux build host with:
#   - a Linux kernel source tree (or prebuilt vmlinuz) you provide
#   - busybox or a minimal userland for the initramfs
#   - openrc built for the target (from the OpenRC project)
#   - grub-mkrescue + xorriso
#   - the `de` package manager built from pkgmgr/de.cpp
#
# It is intentionally explicit rather than magic, since assembling a real
# bootable Linux distro has real prerequisites that can't be faked.
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
WORK="${WORK:-/tmp/uhl-build}"
ISO_OUT="${ISO_OUT:-$ROOT_DIR/undos-hat-linux.iso}"

echo "==> Undo's Hat Linux ISO builder"
echo "    work dir: $WORK"
echo "    output:   $ISO_OUT"

rm -rf "$WORK"
mkdir -p "$WORK/iso/boot/grub" "$WORK/root"

# 1. Kernel: copy in a prebuilt vmlinuz you supply via $KERNEL_IMAGE.
if [[ -n "${KERNEL_IMAGE:-}" && -f "$KERNEL_IMAGE" ]]; then
    cp "$KERNEL_IMAGE" "$WORK/iso/boot/vmlinuz"
else
    echo "!! KERNEL_IMAGE not set — supply a built Linux kernel image."
    echo "   e.g. KERNEL_IMAGE=/path/to/vmlinuz $0"
fi

# 2. Initramfs: copy one in via $INITRAMFS_IMAGE, or build a minimal one
#    from busybox + openrc-init here (left as a project TODO).
if [[ -n "${INITRAMFS_IMAGE:-}" && -f "$INITRAMFS_IMAGE" ]]; then
    cp "$INITRAMFS_IMAGE" "$WORK/iso/boot/initramfs.img"
else
    echo "!! INITRAMFS_IMAGE not set — supply a prebuilt initramfs, or extend"
    echo "   this script to assemble one from busybox + openrc-init."
fi

# 3. GRUB config from this repo.
cp "$ROOT_DIR/boot/grub/grub.cfg" "$WORK/iso/boot/grub/grub.cfg"

# 4. Build the `de` package manager and stage it into the root filesystem
#    that will live inside the initramfs / root partition image.
g++ -std=c++17 -O2 -o "$WORK/root/de" "$ROOT_DIR/pkgmgr/de.cpp"
mkdir -p "$WORK/root/usr/bin" "$WORK/root/var/lib/de"
cp "$WORK/root/de" "$WORK/root/usr/bin/de"
cp -r "$ROOT_DIR/repo/packages" "$WORK/root/var/lib/de/repo"

# 5. Stage OpenRC service files.
mkdir -p "$WORK/root/etc/init.d" "$WORK/root/etc/conf.d"
cp -r "$ROOT_DIR/openrc/init.d/." "$WORK/root/etc/init.d/"
cp -r "$ROOT_DIR/openrc/conf.d/." "$WORK/root/etc/conf.d/"

# 6. Build the bootable ISO with GRUB.
if command -v grub-mkrescue >/dev/null 2>&1; then
    grub-mkrescue -o "$ISO_OUT" "$WORK/iso"
    echo "==> ISO written to $ISO_OUT"
else
    echo "!! grub-mkrescue not found on this host — install grub-pc-bin/xorriso"
    echo "   (e.g. 'apt install grub-pc-bin grub-common xorriso' on Debian/Ubuntu)"
    echo "   then re-run this script."
fi
