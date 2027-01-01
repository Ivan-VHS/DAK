# Сборка Noi 1.5.2 для Windows x64

Сборка выполняется на Windows 10/11 x64. Нужны Python 3.10+ с Tcl/Tk, PowerShell, полный shared-runtime FFmpeg `bin` (включая `ffplay.exe`, `ffmpeg.exe`, `ffprobe.exe` и DLL) и Inno Setup 6 для создания единого установщика.

Из корня проекта:

```powershell
$env:NOI_FFMPEG_DIR = 'C:\Tools\ffmpeg\bin'
.\Build-Noi-Windows.cmd
```

Сценарий проверяет среду, ставит зависимости в `.build-venv`, выполняет asset self-check, UI contract и release gate, собирает onedir-приложение PyInstaller и копирует полный FFmpeg runtime рядом с `Noi.exe`.

Результаты:

- `dist\Noi\Noi.exe` — запускаемый каталог приложения вместе с Python/Tk и FFmpeg runtime.
- `dist\installer\Noi-Setup-1.5.2-x64.exe` — Inno Setup installer, если доступен `ISCC.exe`.

Не переносите один `Noi.exe` отдельно от его PyInstaller runtime и FFmpeg DLL. Если Inno Setup не установлен, сценарий может подготовить каталог приложения, но не объявляет установщик созданным. В Linux-среде Windows PE/Setup не собирались.
