#!/usr/bin/env bash
set -euo pipefail

autostart=0
for arg in "$@"; do
    case "$arg" in
        --autostart) autostart=1 ;;
        *) echo "Unknown option: $arg" >&2; exit 2 ;;
    esac
done

bundle_root="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
executable="$bundle_root/bin/dak_mora_native"
if [[ ! -x "$executable" ]]; then
    echo "Native Mora executable was not found: $executable" >&2
    exit 1
fi

python_cmd=""
for candidate in python3 python; do
    if command -v "$candidate" >/dev/null 2>&1; then
        if "$candidate" -c 'import sys; raise SystemExit(0 if sys.version_info >= (3, 10) else 1)' >/dev/null 2>&1; then
            python_cmd="$(command -v "$candidate")"
            break
        fi
    fi
done
if [[ -z "$python_cmd" ]]; then
    echo "Python 3.10+ is required for the Reaper policy runtime." >&2
    exit 1
fi

install_root="$HOME/.local/opt/duck-mora"
applications_dir="$HOME/.local/share/applications"
autostart_dir="$HOME/.config/autostart"
bin_dir="$HOME/.local/bin"

mkdir -p "$install_root" "$applications_dir" "$bin_dir"
cp -a "$bundle_root/." "$install_root/"
chmod +x "$install_root/bin/dak_mora_native"

cat > "$applications_dir/duck-mora.desktop" <<EOF
[Desktop Entry]
Type=Application
Name=Duck Mora
Comment=Native Duck desktop companion
Exec="$install_root/bin/dak_mora_native"
Icon=$install_root/share/duck/mora/icon.svg
Terminal=false
Categories=System;Utility;
StartupWMClass=dak_mora_native
EOF
chmod 644 "$applications_dir/duck-mora.desktop"
ln -sfn "$install_root/bin/dak_mora_native" "$bin_dir/duck-mora"

if [[ "$autostart" -eq 1 ]]; then
    mkdir -p "$autostart_dir"
    cp "$applications_dir/duck-mora.desktop" "$autostart_dir/duck-mora.desktop"
fi

if command -v update-desktop-database >/dev/null 2>&1; then
    update-desktop-database "$applications_dir" >/dev/null 2>&1 || true
fi

printf 'Duck Mora installed to %s\n' "$install_root"
printf 'Launch from the application menu or run: %s\n' "$bin_dir/duck-mora"
printf 'Python runtime: %s\n' "$python_cmd"
