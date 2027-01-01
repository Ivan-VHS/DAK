# Сборка Noi 1.5.2 для Windows x64

## Среда сборки

- Windows 10/11 x64.
- Python 3.10+ установлен с Tcl/Tk.
- PowerShell 5.1+.
- Полный shared FFmpeg `bin` каталог: `ffplay.exe`, `ffmpeg.exe`, `ffprobe.exe` и DLL.
- Inno Setup 6 — для создания единого `Noi-Setup-1.5.2-x64.exe`.

## Один запуск

Открой PowerShell в корне проекта:

```powershell
$env:NOI_FFMPEG_DIR = 'C:\Tools\ffmpeg\bin'
.\packaging\windows\build_windows.ps1
```

Скрипт проверяет Python/Tk, наличие всех трёх FFmpeg tools и DLL, устанавливает build requirements, выполняет self-check/release-check, собирает PyInstaller onedir-пакет и только затем копирует FFmpeg runtime. При отсутствии обязательной части сборка прекращается.

## Результаты

- `dist\Noi\Noi.exe` — исполняемый файл в каталоге с библиотеками.
- `dist\installer\Noi-Setup-1.5.2-x64.exe` — Inno Setup installer, если установлен Inno Setup 6.

`Noi.exe` не является standalone одним файлом: рядом должны находиться его PyInstaller runtime, FFmpeg tools и DLL. Installer разворачивает весь каталог. Не переносить один `Noi.exe` отдельно.

## Лицензирование FFmpeg

Используй дистрибутив FFmpeg с лицензией, совместимой с планируемым распространением. Сохрани соответствующие `LICENSE`, notices, build configuration и исходные ссылки; GPL-варианты могут накладывать дополнительные обязанности. У Noi нет права автоматически перепубликовывать чужой FFmpeg build как собственный.
