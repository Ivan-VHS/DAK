# Noi 1.5.2 — быстрый старт

## Требования

- Windows 10/11 или Linux desktop.
- Python 3.10+ с Tkinter для запуска из исходников.
- FFmpeg runtime: `ffplay`, `ffmpeg` и желательно `ffprobe`.

## Запуск из исходников (Windows)

```powershell
py -3 -m venv .venv
.\.venv\Scripts\python.exe -m pip install -e .
.\.venv\Scripts\python.exe -m noi
```

## Запуск из исходников (Linux)

```bash
python3 -m venv .venv
. .venv/bin/activate
python -m pip install -e .
python -m noi
```

## Управление

- `Ctrl+O` — открыть файл; `Ctrl+U` — открыть URL.
- `Space` / `K` — пауза / воспроизведение; `F` — полный экран; `M` — mute.
- `←` / `→` — перемотка на 5 секунд; `J` / `L` — на 10 секунд.
- `,` / `.` — предыдущий / следующий кадр.
- `[` / `]` — громкость; `Q` — очередь; `I` — инспектор.
- `Ctrl+K` — Command Deck. Seek остаётся доступным при автоскрытии интерфейса.

## Windows EXE и установщик

Сборка выполняется на Windows. `NOI_FFMPEG_DIR` должен указывать на полный каталог FFmpeg `bin` с `ffplay.exe`, `ffmpeg.exe`, `ffprobe.exe` и всеми runtime DLL:

```powershell
$env:NOI_FFMPEG_DIR = 'C:\Tools\ffmpeg\bin'
.\Build-Noi-Windows.cmd
```

Скрипт создаёт `dist\Noi\Noi.exe` и при наличии Inno Setup 6 — `dist\installer\Noi-Setup-1.5.2-x64.exe`. При неполном FFmpeg runtime сборка завершается ошибкой, а не выпускает заведомо неработающий пакет. Подробности: `WINDOWS-BUILD-RU.md` и `packaging/windows/BUILD_WINDOWS_RU.md`.

## Граница аудио

Noi воспроизводит звуковую дорожку видео, поддерживает выбор аудиопотока, громкость и A/V sync. Мастеринг, loudness, эффекты и stem-production остаются в VentuSample и не входят в Noi.
