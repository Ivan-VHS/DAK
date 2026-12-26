#!/usr/bin/env bash
set -euo pipefail

rm -f "$HOME/.local/share/applications/duck-mora.desktop"
rm -f "$HOME/.config/autostart/duck-mora.desktop"
rm -f "$HOME/.local/bin/duck-mora"
rm -rf "$HOME/.local/opt/duck-mora"

echo "Duck Mora application files removed. User settings were preserved."
