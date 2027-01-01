#!/usr/bin/env sh
set -eu
HERE=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
DATA_HOME=${XDG_DATA_HOME:-"$HOME/.local/share"}
BIN_DIR="$HOME/.local/bin"
APP_DIR="$DATA_HOME/dak-shell"
APPLICATIONS_DIR="$DATA_HOME/applications"

for required in dak-desktop mora/apps.json catalogs/native-launchers.v1.json federation/mora-workbenches.v1.json design-system/mora/mora-native.qss design-system/dak-shell/qt/sovereign-dark.qss design-system/dak-shell/qt/plasma-night.qss design-system/dak-shell/qt/crimson-alert.qss; do
  if [ ! -e "$HERE/$required" ]; then
    printf "DAK Shell package is incomplete: %s\n" "$required" >&2
    exit 2
  fi
done

mkdir -p "$APP_DIR" "$BIN_DIR" "$APPLICATIONS_DIR"
cp -a "$HERE/dak-desktop" "$APP_DIR/dak-desktop"
for directory in mora catalogs federation design-system; do
  rm -rf "$APP_DIR/$directory"
  cp -a "$HERE/$directory" "$APP_DIR/$directory"
done
chmod 0755 "$APP_DIR/dak-desktop"
ln -sfn "$APP_DIR/dak-desktop" "$BIN_DIR/dak-shell"
cat > "$APPLICATIONS_DIR/dak-shell.desktop" <<EOF
[Desktop Entry]
Type=Application
Name=DAK Shell
Comment=DAK Mora desktop companion
Exec="$BIN_DIR/dak-shell"
Terminal=false
Categories=Utility;System;
EOF
printf "DAK Shell installed for this user. Launch it from the application menu or run: %s\n" "$BIN_DIR/dak-shell"
printf "Qt 6 runtime libraries must be installed by your distribution package manager.\n"