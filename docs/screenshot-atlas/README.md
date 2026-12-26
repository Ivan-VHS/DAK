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
| Mora Desktop | 1600 × 1000 CSS px | √10× DPR | 5060 × 3162 PNG px |
| DAK ANTHEM Mobile | 430 × 932 CSS px | √10× DPR | 1361 × 2947 PNG px |
| Mora Control Center | 1600 × 1000 CSS px | √10× DPR | 5060 × 3162 PNG px |

Захват использует Chromium, отключает анимации, ждёт готовности интерфейса и шрифтов, сохраняет тот же CSS viewport и aspect ratio, но с десятикратным количеством выходных пикселей (DPR = √10). Скрипт дополнительно проверяет горизонтальное переполнение и записывает геометрию корневой поверхности в latest.json.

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

## Coverage by branch and commit

Workflow [DAK Branch Preview Matrix](../../.github/workflows/dak-branch-preview.yml) creates an independent preview for each exact commit revision:

- Every push to any branch captures every commit included in that push.
- Every pull-request update captures every commit currently included in the pull request.
- Manual `workflow_dispatch` accepts either a branch/tag in `target_ref` or an exact full SHA in `target_sha`. A SHA takes precedence over the ref.
- Each revision gets its own `dak-preview-<short-sha>` artifact, containing the three PNG captures, `latest.json`, and a standalone `preview.html` gallery. Artifacts are retained for 30 days.
- A single push or pull-request event is limited to 256 revisions because of the GitHub Actions matrix limit. Larger ranges must be split into smaller pushes or manually requested by SHA.

This is forward coverage, not a claim that GitHub has already rendered every historical revision. Existing branch heads and older commits must be selected explicitly through the workflow's manual run; no history is rewritten and no branch is modified by a preview job.

A successful browser capture is evidence only for the browser-hosted Mora Desktop, DAK ANTHEM and Control Center shells at that exact SHA. It is not evidence of a booted DAK kernel, native kernel-launched desktop, hardware driver support, or a completed ISO.
