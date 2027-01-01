# Linux user-local installation

Extract the package, install the Qt 6 runtime libraries required by your distribution, and run:

```sh
./install-linux.sh
```

The installer copies the executable and its matching Mora catalog/theme runtime to `$XDG_DATA_HOME/dak-shell` (or `~/.local/share/dak-shell`), creates a user-local command and application-menu entry, and does not use sudo or change the system desktop session.

Remove the user-local installation with:

```sh
./uninstall-linux.sh
```