# Windows user-local installation

1. Extract the `dak-shell-windows-x64.zip` archive.
2. Open PowerShell in the extracted folder.
3. Run:

```powershell
powershell -ExecutionPolicy Bypass -File .\install-windows.ps1
```

The installer checks that the Mora application catalog, federation registry and all three theme stylesheets are present, then copies the package to `%LOCALAPPDATA%\Programs\DAK Shell` and creates a Start Menu shortcut. It does not require administrator access, replace Explorer, change shell registry values or install a system service.

Uninstall from the same extracted folder with:

```powershell
powershell -ExecutionPolicy Bypass -File .\uninstall-windows.ps1
```

Choose a desktop theme from PowerShell before starting the app:

```powershell
$env:DAK_SHELL_THEME = 'plasma-night' # sovereign-dark, plasma-night, crimson-alert
& "$env:LOCALAPPDATA\Programs\DAK Shell\dak-desktop.exe"
```