# Pytyliki PocketLab

Измерения, диагностика и инженерные помощники.

Этот каталог объединяет **5 мини-приложений** из `Ivan-VHS/Pytyliki`. Исходники не перемещаются и не дублируются.

## Запуск

Из корня репозитория:

```sh
python -m http.server 4170 --directory mini-apps
```

Откройте http://127.0.0.1:4170/. Каталог работает локально без CDN и внешних библиотек.

## Состав

| Мини-приложение | Источник | Статус |
|---|---|---|
| Native CLI | `src/cli.c` | primary |
| Benchmark CLI | `src/benchstats_cli.c` | tool |
| Benchmark Compare | `scripts/compare_benchmarks.py` | tool |
| Security Audit | `scripts/security_audit.py` | tool |
| Fuzz Smoke | `scripts/fuzz_smoke.py` | tool |

## Граница исполнения

Оболочка предоставляет поиск, фильтры, карточки, ссылки на исходники и копирование локального пути. Она не исполняет команды из браузера и не подменяет CLI/desktop-точки входа инструментов. Способ запуска и права остаются определёнными в документации Pytyliki.
