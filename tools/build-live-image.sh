#!/bin/sh
set -eu

ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
WORKDIR=${DUCK_LIVE_WORKDIR:-${DUCKOS_LIVE_WORKDIR:-"$ROOT/build/live-image"}}
REAPER_SOURCE=${REAPER_SOURCE_DIR:-}
PYTYLIKI_SOURCE=${PYTYLIKI_SOURCE_DIR:-}

if [ "$(id -u)" -ne 0 ]; then
    echo "Run this build as root (for example: sudo tools/build-live-image.sh)." >&2
    exit 1
fi
for tool in lb rsync; do
    if ! command -v "$tool" >/dev/null 2>&1; then
        echo "Missing build tool: $tool. Install live-build and rsync first." >&2
        exit 1
    fi
done

mkdir -p "$WORKDIR"
cd "$WORKDIR"
mkdir -p config/includes.chroot/usr/share/dak/source

SIGNING_KEY=${DAK_INSTALLER_SIGNING_KEY_FILE:-}
if [ -n "$SIGNING_KEY" ]; then
    if [ ! -f "$SIGNING_KEY" ]; then
        echo "DAK_INSTALLER_SIGNING_KEY_FILE does not point to a private key file." >&2
        exit 1
    fi
    command -v openssl >/dev/null 2>&1 || { echo "openssl is required for image signing." >&2; exit 1; }
    install -d -m 0755 config/includes.chroot/usr/share/dak/keys
    openssl pkey -in "$SIGNING_KEY" -pubout \
        -out config/includes.chroot/usr/share/dak/keys/installer-release.pem
    chmod 0644 config/includes.chroot/usr/share/dak/keys/installer-release.pem
fi
rsync -a --delete --exclude .git --exclude build --exclude .venv --exclude Reaper "$ROOT/" \
    config/includes.chroot/usr/share/duckos/source/
if [ -n "$PYTYLIKI_SOURCE" ]; then
    if [ ! -f "$PYTYLIKI_SOURCE/CMakeLists.txt" ] ||
       [ ! -f "$PYTYLIKI_SOURCE/duck-system-suite/catalog.v1.json" ]; then
        echo "PYTYLIKI_SOURCE_DIR must point to a Pytyliki checkout containing Duck System Suite 563." >&2
        exit 1
    fi
    mkdir -p config/includes.chroot/usr/share/duckos/Pytyliki
    rsync -a --delete --exclude .git --exclude build --exclude .venv \
        "$PYTYLIKI_SOURCE/" config/includes.chroot/usr/share/duckos/Pytyliki/
fi
if [ -n "$REAPER_SOURCE" ]; then
    if [ ! -d "$REAPER_SOURCE/reaper" ] || [ ! -f "$REAPER_SOURCE/pyproject.toml" ]; then
        echo "REAPER_SOURCE_DIR must point to a Reaper checkout." >&2
        exit 1
    fi
    mkdir -p config/includes.chroot/usr/share/dak/Reaper
    rsync -a --delete --exclude .git "$REAPER_SOURCE/" \
        config/includes.chroot/usr/share/dak/Reaper/
fi
mkdir -p config/package-lists config/hooks/live
cp "$ROOT/packaging/live-build/duckos.list.chroot" config/package-lists/duckos.list.chroot
install -m 0755 "$ROOT/packaging/live-build/0500-install-dak.hook.chroot" \
    config/hooks/live/0500-install-dak.hook.chroot

lb config \
    --distribution stable \
    --architectures amd64 \
    --binary-images iso-hybrid \
    --debian-installer live \
    --archive-areas "main contrib non-free non-free-firmware" \
    --apt-recommends true \
    --bootappend-live "boot=live components hostname=duck username=duck"
lb build

if [ -n "$SIGNING_KEY" ]; then
    ROOTFS_DIR="$WORKDIR/chroot"
    if [ ! -d "$ROOTFS_DIR/etc" ] || [ ! -d "$ROOTFS_DIR/boot" ]; then
        echo "Live-build did not retain its chroot tree; cannot export a signed installable rootfs." >&2
        exit 1
    fi
    PAYLOAD_DIR="$WORKDIR/installer-payload"
    rm -rf "$PAYLOAD_DIR"
    mkdir -p "$PAYLOAD_DIR"
    ROOTFS_ARCHIVE="$PAYLOAD_DIR/rootfs.tar.gz"
    echo "Exporting signed DAK userspace root filesystem..."
    tar --numeric-owner --xattrs --acls \
        --exclude='./dev/*' --exclude='./proc/*' --exclude='./sys/*' \
        --exclude='./run/*' --exclude='./tmp/*' --exclude='./mnt/*' \
        --exclude='./media/*' --exclude='./var/cache/apt/archives/*' \
        --exclude='./var/lib/apt/lists/*' \
        -C "$ROOTFS_DIR" -czf "$ROOTFS_ARCHIVE" .
    PAYLOAD_SHA256=$(sha256sum "$ROOTFS_ARCHIVE" | awk '{print $1}')
    VERSION=$(git -C "$ROOT" describe --tags --always 2>/dev/null || git -C "$ROOT" rev-parse --short HEAD)
    cat > "$PAYLOAD_DIR/manifest.json" <<EOF
{
  "schema": "dak.install-rootfs/v1",
  "version": "$VERSION",
  "architecture": "x86_64",
  "firmware": ["uefi"],
  "payload": "rootfs.tar.gz",
  "sha256": "$PAYLOAD_SHA256",
  "signature": "manifest.sig"
}
EOF
    openssl dgst -sha256 -sign "$SIGNING_KEY" \
        -out "$PAYLOAD_DIR/manifest.sig" "$PAYLOAD_DIR/manifest.json"
    chmod 0644 "$PAYLOAD_DIR/manifest.json" "$PAYLOAD_DIR/manifest.sig" "$ROOTFS_ARCHIVE"
    echo "Signed DAK installer rootfs bundle: $PAYLOAD_DIR"
else
    echo "No DAK_INSTALLER_SIGNING_KEY_FILE supplied; no trusted install rootfs bundle was produced."
fi

echo "DAK Live ISO build completed in $WORKDIR"
