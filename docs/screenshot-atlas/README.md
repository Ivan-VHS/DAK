# DAK Screenshot Atlas

Единый каталог визуальных доказательств для DAK и приложений Ivan-VHS.

## Классы доказательств

- **Fresh browser capture** — PNG снят Playwright/Chromium с реально загруженной оболочки из проверяемого checkout.
- **Repository snapshot** — изображение уже хранится в исходном репозитории. Дата означает последний commit изображения, а не обязательно время запуска.
- **Concept** — SVG/иллюстрация/плакат. Это не screenshot приложения.
- **CLI / no GUI** — проект не заявляет графическое окно; здесь уместен терминальный session capture, а не фиктивный GUI.

Концепт не выдаётся за работающий интерфейс. Demo-показатели оболочек остаются явно помеченными как demo/local preview.

## Профили browser capture

| Surface | Viewport | Device scale | Format |
|---|---:|---:|---|
| Mora Desktop | 1600 × 1000 | 1× | PNG |
| DAK ANTHEM Mobile | 430 × 932 | 2× | PNG |
| Mora Control Center | 1600 × 1000 | 1× | PNG |

Захват использует Chromium, отключает анимации, ждёт готовности интерфейса и шрифтов, сохраняет viewport без искусственного увеличения масштаба.

## Локальный запуск

Из корня репозитория:

    npm install --no-save playwright
    npx playwright install chromium
    node tools/screenshot-atlas/capture.mjs

PNG появятся в docs/screenshot-atlas/captures/, результат и метаданные — в latest.json.

Можно захватывать уже запущенный host через SCREENSHOT_ATLAS_BASE_URL; тогда скрипт не поднимает собственный Python static server.

## CI

- Pull request: сделать browser capture и загрузить artifact для review, не коммитить файлы в PR-ветку.
- Push в main и ручной запуск на main: обновить committed captures/latest.json.
- Native Qt/Tk/Win32/Slint-приложения не получают метку Fresh browser capture. Для них нужен отдельный Windows build-and-window qualification с идентификатором процесса, реальным top-level окном и DPI evidence.

## Native-window qualification

Требования к реальным окнам и Per-Monitor-V2 описаны в ../NATIVE_DESKTOP_QUALIFICATION.md. Browser screenshot не подтверждает наличие kernel desktop session. Для multi-monitor PASS нужен runner с несколькими активными дисплеями и разными DPI.
