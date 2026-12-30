#!/usr/bin/env bash
set -euo pipefail
mode=apply
for arg in "$@"; do
  case "$arg" in --apply) mode=apply;; --no-apply) mode=install;; --uninstall) mode=uninstall;; *) echo "Usage: $0 [--no-apply|--apply|--uninstall]" >&2; exit 2;; esac
done
root="$(cd -- "$(dirname -- "$0")" && pwd)"
data_home="$HOME/.local/share"
if printenv XDG_DATA_HOME >/dev/null 2>&1; then data_home="$(printenv XDG_DATA_HOME)"; fi
config_home="$HOME/.config"
if printenv XDG_CONFIG_HOME >/dev/null 2>&1; then config_home="$(printenv XDG_CONFIG_HOME)"; fi
name=DAK-Signal; target="$data_home/icons/$name"; backup="$config_home/DAK/cursor-theme-backup.env"
if [[ "$mode" == uninstall ]]; then
  if [[ -f "$backup" ]]; then
    # shellcheck disable=SC1090
    source "$backup"
    case "$DAK_BACKEND" in
      gnome) gsettings set org.gnome.desktop.interface cursor-theme "$DAK_OLD_THEME" || true;;
      xfce) xfconf-query -c xsettings -p /Gtk/CursorThemeName --create --type string --set "$DAK_OLD_THEME" || true;;
      kde)
        kwriteconfig6 --file "$HOME/.config/kcminputrc" --group Mouse --key cursorTheme "$DAK_OLD_THEME" || true
        if command -v qdbus6 >/dev/null 2>&1; then qdbus6 org.kde.KWin /KWin reconfigure >/dev/null 2>&1 || true; fi
        ;;
    esac
    rm -f "$backup"
  fi
  rm -rf "$target"; echo "Removed DAK Signal; saved host cursor setting restored when available."; exit 0
fi
source_dir="$root/dist/linux/$name"
[[ -d "$source_dir/cursors" && -f "$source_dir/index.theme" ]] || { echo "Build assets first with tools/build_theme.py." >&2; exit 1; }
mkdir -p "$(dirname "$target")"; rm -rf "$target"; cp -a "$source_dir" "$target"
if [[ "$mode" == install ]]; then echo "Installed DAK Signal for this user. Run --apply to activate."; exit 0; fi
mkdir -p "$(dirname "$backup")"
if [[ -e "$backup" ]]; then
  # shellcheck disable=SC1090
  source "$backup"
  active_theme=""
  case "$DAK_BACKEND" in
    gnome) active_theme="$(gsettings get org.gnome.desktop.interface cursor-theme 2>/dev/null | tr -d "'\"" || true)";;
    xfce) active_theme="$(xfconf-query -c xsettings -p /Gtk/CursorThemeName 2>/dev/null || true)";;
    kde) active_theme="$(kreadconfig6 --file "$HOME/.config/kcminputrc" --group Mouse --key cursorTheme 2>/dev/null || true)";;
  esac
  if [[ "$active_theme" == "$name" ]]; then
    echo "DAK Signal is already active; refreshed cursor assets are in place."
    exit 0
  fi
  echo "A cursor rollback snapshot already exists and another theme is active. Run --uninstall first." >&2
  exit 1
fi
quote(){ printf "%q" "$1"; }
if command -v gsettings >/dev/null 2>&1 && gsettings list-keys org.gnome.desktop.interface 2>/dev/null | grep -qx cursor-theme; then
  old="$(gsettings get org.gnome.desktop.interface cursor-theme | tr -d "'\"")"
  printf 'DAK_BACKEND=gnome\nDAK_OLD_THEME=%s\n' "$(quote "$old")" > "$backup"
  if ! gsettings set org.gnome.desktop.interface cursor-theme "$name"; then
    rm -f "$backup"
    echo "DAK-Signal is installed, but GNOME could not update the current session. Select it in Mouse & Touchpad settings."
    exit 0
  fi
elif command -v xfconf-query >/dev/null 2>&1; then
  old="$(xfconf-query -c xsettings -p /Gtk/CursorThemeName 2>/dev/null || true)"
  printf 'DAK_BACKEND=xfce\nDAK_OLD_THEME=%s\n' "$(quote "$old")" > "$backup"
  if ! xfconf-query -c xsettings -p /Gtk/CursorThemeName --create --type string --set "$name"; then
    rm -f "$backup"
    echo "DAK-Signal is installed, but XFCE could not update the current session. Select it in Mouse settings."
    exit 0
  fi
elif command -v kwriteconfig6 >/dev/null 2>&1; then
  old="$(kreadconfig6 --file "$HOME/.config/kcminputrc" --group Mouse --key cursorTheme 2>/dev/null || true)"
  printf 'DAK_BACKEND=kde\nDAK_OLD_THEME=%s\n' "$(quote "$old")" > "$backup"
  kwriteconfig6 --file "$HOME/.config/kcminputrc" --group Mouse --key cursorTheme "$name"
  if command -v qdbus6 >/dev/null 2>&1; then qdbus6 org.kde.KWin /KWin reconfigure >/dev/null 2>&1 || true; fi
else
  rm -f "$backup"; echo "Installed. Select DAK-Signal in desktop mouse settings."; exit 0
fi
echo "Activated DAK Signal; some desktop sessions need sign-out/in."
