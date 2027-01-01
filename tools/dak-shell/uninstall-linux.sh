#!/usr/bin/env sh
set -eu
DATA_HOME=${XDG_DATA_HOME:-"$HOME/.local/share"}
rm -f "$HOME/.local/bin/dak-shell" "$DATA_HOME/applications/dak-shell.desktop"
rm -rf "$DATA_HOME/dak-shell"
printf "%s\n" "DAK Shell user installation removed. User settings outside the app directory are untouched."