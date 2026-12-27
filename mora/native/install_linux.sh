#!/usr/bin/env bash
set -euo pipefail

autostart=0
apply_cursors=1
for arg in "$@"; do
    case "$arg" in
        --autostart) autostart=1 ;;
        --no-cursor-apply) apply_cursors=0 ;;
        *) echo "Unknown option: $arg" >&2; exit 2 ;;
    esac
done

bundle_root="$(cd -- "$(dirname -- "$0")" && pwd)"
executable="$bundle_root/bin/dak_mora_native"
if [[ ! -x "$executable" ]]; then
    echo "Native Mora executable was not found: $executable" >&2
    exit 1
fi
if [[ ! -d "$bundle_root/lib" ]] || ! compgen -G "$bundle_root/lib/libQt6Widgets.so*" >/dev/null; then
    echo "Qt 6 runtime libraries are missing from this Linux bundle." >&2
    exit 1
fi
if [[ ! -f "$bundle_root/plugins/platforms/libqxcb.so" ]]; then
    echo "Qt xcb platform plugin is missing from this Linux bundle." >&2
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

install_root="$HOME/.local/opt/dak-mora"
applications_dir="$HOME/.local/share/applications"
autostart_dir="$HOME/.config/autostart"
bin_dir="$HOME/.local/bin"

mkdir -p "$install_root" "$applications_dir" "$bin_dir"
cp -a "$bundle_root/." "$install_root/"
chmod +x "$install_root/bin/dak_mora_native"

cursor_installer="$install_root/share/duck/mora/cursors/install-linux.sh"
if [[ ! -f "$cursor_installer" ]]; then
    echo "DAK Signal cursor installer is missing from the Mora bundle: $cursor_installer" >&2
    exit 1
fi
if [[ "$apply_cursors" -eq 1 ]]; then
    bash "$cursor_installer"
else
    bash "$cursor_installer" --no-apply
fi

cat > "$install_root/bin/dak-mora" <<'LAUNCHER'
#!/usr/bin/env bash
set -euo pipefail
app_dir="$(cd -- "$(dirname -- "$0")" && pwd)"
export LD_LIBRARY_PATH="$app_dir/../lib:$(printenv LD_LIBRARY_PATH 2>/dev/null || true)"
export QT_PLUGIN_PATH="$app_dir/../plugins"
export QT_QPA_PLATFORM_PLUGIN_PATH="$app_dir/../plugins/platforms"
exec "$app_dir/dak_mora_native" "$@"
LAUNCHER
chmod +x "$install_root/bin/dak-mora"

cat > "$applications_dir/dak-mora.desktop" <<EOF
[Desktop Entry]
Type=Application
Name=DAK Mora
Comment=Native DAK desktop companion
Exec="$install_root/bin/dak-mora"
Icon=$install_root/share/duck/mora/icon.svg
Terminal=false
Categories=System;Utility;
StartupWMClass=dak_mora_native
EOF
chmod 644 "$applications_dir/dak-mora.desktop"
ln -sfn "$install_root/bin/dak-mora" "$bin_dir/dak-mora"

if [[ "$autostart" -eq 1 ]]; then
    mkdir -p "$autostart_dir"
    cp "$applications_dir/dak-mora.desktop" "$autostart_dir/dak-mora.desktop"
fi

if command -v update-desktop-database >/dev/null 2>&1; then
    update-desktop-database "$applications_dir" >/dev/null 2>&1 || true
fi

printf 'DAK Mora installed to %s\n' "$install_root"
printf 'Launch from the application menu or run: %s\n' "$bin_dir/dak-mora"
if [[ "$apply_cursors" -eq 1 ]]; then
    printf 'DAK Signal setup completed; unsupported Linux desktops may require manual theme selection.\n'
else
    printf 'Cursor files are installed; host cursor settings were left unchanged.\n'
fi
printf 'Python runtime: %s\n' "$python_cmd"
