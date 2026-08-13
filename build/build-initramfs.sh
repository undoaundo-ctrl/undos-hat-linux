#!/usr/bin/env bash
# build-initramfs.sh — assembles a minimal initramfs for Undo's Hat Linux
#
# Uses busybox for the userland and boots straight to a shell with the
# `de` package manager and the repo's example package already staged.
# This is intentionally the "live boot" tier: enough to prove the kernel
# + initramfs + de pipeline actually works end to end. Wiring in real
# OpenRC as PID 1 is the natural next step once this boots cleanly (see
# the "Next: real OpenRC" section at the bottom of this file).
#
# Requirements on the BUILD HOST (not this repo):
#   - busybox (static build) — Debian/Ubuntu: `apt install busybox-static`
#                               Fedora:        `dnf install busybox`
#   - cpio, gzip (standard on any Linux box)
#   - g++ (to build de)
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
WORK="${WORK:-/tmp/uhl-initramfs}"
OUT="${OUT:-$ROOT_DIR/initramfs.img}"

BUSYBOX_BIN="$(command -v busybox || true)"
if [[ -z "$BUSYBOX_BIN" ]]; then
    echo "!! busybox not found on this host."
    echo "   Debian/Ubuntu: sudo apt install busybox-static"
    echo "   Fedora:        sudo dnf install busybox"
    exit 1
fi

echo "==> Building initramfs"
echo "    busybox: $BUSYBOX_BIN"
echo "    work:    $WORK"
echo "    output:  $OUT"

rm -rf "$WORK"
mkdir -p "$WORK"/{bin,sbin,etc,proc,sys,dev,tmp,usr/bin,var/lib/de,etc/init.d,etc/conf.d}

# 1. Stage busybox and its applet symlinks.
cp "$BUSYBOX_BIN" "$WORK/bin/busybox"
for applet in $("$WORK/bin/busybox" --list); do
    ln -sf /bin/busybox "$WORK/bin/$applet"
done

# 2. Build and stage `de`, plus the example repo.
g++ -std=c++17 -O2 -o "$WORK/usr/bin/de" "$ROOT_DIR/pkgmgr/de.cpp"
cp -r "$ROOT_DIR/repo/packages" "$WORK/var/lib/de/repo"

# 3. Stage OpenRC-style service files (not yet executed by real OpenRC —
#    see the note at the bottom — but present so you can inspect/extend).
cp -r "$ROOT_DIR/openrc/init.d/." "$WORK/etc/init.d/"
cp -r "$ROOT_DIR/openrc/conf.d/." "$WORK/etc/conf.d/"

# 4. The /init script PID 1 runs. Mounts core filesystems, sets up DE_*
#    env vars, prints a banner, and drops to an interactive busybox shell.
cat > "$WORK/init" <<'EOF'
#!/bin/busybox sh
/bin/busybox mount -t proc proc /proc
/bin/busybox mount -t sysfs sys /sys
/bin/busybox mount -t devtmpfs dev /dev 2>/dev/null || /bin/busybox mdev -s

export DE_REPO=/var/lib/de/repo
export DE_ROOT=/
export DE_DB=/var/lib/de/installed.db
export PATH=/bin:/sbin:/usr/bin

clear
echo "=================================================="
echo "  Undo's Hat Linux -- live boot (initramfs shell)"
echo "=================================================="
echo "Try:  de search hello   |   de install hello   |   de list"
echo

exec /bin/busybox sh
EOF
chmod +x "$WORK/init"

# 5. Pack it.
( cd "$WORK" && find . -print0 | cpio --null -ov --format=newc 2>/dev/null | gzip -9 > "$OUT" )
echo "==> initramfs written to $OUT"
echo
echo "Test boot directly with QEMU (no GRUB/ISO needed for this step):"
echo "  qemu-system-x86_64 -kernel /boot/vmlinuz-\$(uname -r) \\"
echo "                     -initrd $OUT \\"
echo "                     -append \"console=ttyS0\" -nographic -m 512"
echo
echo "(On Debian/Ubuntu you may need: sudo apt install qemu-system-x86 && sudo chmod +r /boot/vmlinuz-\$(uname -r))"

# ---------------------------------------------------------------------------
# Next: real OpenRC
#
# This initramfs boots to a busybox shell — good enough to prove the whole
# pipeline (kernel -> initramfs -> de) works. To make OpenRC actually PID 1:
#   1. Build/install openrc for the target (https://github.com/OpenRC/openrc)
#   2. Replace the `exec /bin/busybox sh` line above with
#      `exec /sbin/openrc-init`
#   3. Stage openrc's binaries (openrc-init, openrc-run, rc, rc-status,
#      rc-update, etc.) into $WORK/sbin and $WORK/lib alongside busybox
#   4. Run `rc-update add hello default` inside the initramfs build root
#      before packing, so the `hello` service starts automatically
# ---------------------------------------------------------------------------
