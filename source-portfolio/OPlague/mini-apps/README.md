# OPlague Field Kit

Мини-приложения для read-only инвентаризации и анализа устройств.

В приложение собрано **6 мини-приложений** этого репозитория. Их исходники и runtime остаются на своих местах.

## Запуск оболочки

```sh
python -m http.server 4170 --directory mini-apps
```

Откройте http://127.0.0.1:4170/. Работает локально, без CDN и внешних библиотек.

## Состав

| Мини-приложение | Источник | Статус |
|---|---|---|
| OPlague CLI | `tools/oplague_cli.py` | primary |
| Rust / Slint Desktop | `apps/desktop/src/main.rs` | partial |
| Slint UI | `ui/app.slint` | partial |
| PnP Inventory | `tools/pnp_inventory.py` | tool |
| UDRV Inspector | `tools/udrv_inspector.py` | tool |
| Evidence Case | `tools/evidence_case.py` | tool |

## Граница исполнения

Оболочка — каталог и навигатор: поиск, фильтры, карточки, переход к исходнику и копирование пути. Она не исполняет локальный код и не обходит ограничения host/CLI. Подробности запуска и права остаются определёнными исходным инструментом.
