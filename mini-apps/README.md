# Mora Mini Tools

Небольшие системные приложения и помощники Duck.

Контейнер объединяет **9 мини-приложений** из `Ivan-VHS/DAK`. Ни один исходник не переносится и не дублируется.

## Запуск

```sh
python -m http.server 4170 --directory mini-apps
```

Откройте http://127.0.0.1:4170/. Работает локально, без CDN.

## Каталог

| Мини-приложение | Источник | Статус |
|---|---|---|
| Native Desktop Shell | `native/desktop/shell/main.c` | partial |
| Native Compositor | `native/desktop/compositor/main.c` | partial |
| Package Manager | `native/pkg/duckpkg.py` | partial |
| Digital Necropolis | `apps/digital-necropolis/manifest.v1.json` | docs |
| Mora Hardware Panel | `mora/hardware/index.html` | partial |
| Live Image Builder | `tools/build-live-image.sh` | tool |
| Desktop Runner PowerShell | `scripts/run-duck-desktop.ps1` | tool |
| Desktop Runner Shell | `scripts/run-duck-desktop.sh` | tool |
| Structure Check | `scripts/verify_repository_structure.sh` | tool |

## Ограничения

Браузерная оболочка — навигация по инструментам, а не исполнитель команд. Она показывает исходники и копирует пути; запуск происходит через исходный host/CLI с прежними требованиями, тестами и разрешениями.
