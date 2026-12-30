#!/usr/bin/env bash
set -euo pipefail

install_root="$HOME/.local/opt/dak-mora"
cursor_installer="$install_root/share/duck/mora/cursors/install-linux.sh"
if [[ -f "$cursor_installer" ]]; then
    bash "$cursor_installer" --uninstall
fi

rm -f "$HOME/.local/share/applications/dak-mora.desktop"
rm -f "$HOME/.config/autostart/dak-mora.desktop"
rm -f "$HOME/.local/bin/dak-mora"
rm -rf "$install_root"

echo "DAK Mora files removed. Previous current-user cursor settings were restored when available."
