# KUNGEN Dojo Kit

Мини-приложения для офлайн-учебника, каталога техники и контроля методики.

Контейнер объединяет **5 мини-приложений** из `Ivan-VHS/Kungen`. Исходники не перемещаются и не дублируются.

## Запуск оболочки

```sh
python -m http.server 4170
```

Откройте http://127.0.0.1:4170/mini-apps/. Сервер раздаёт корень репозитория, чтобы каталог мог открывать локальные материалы из `docs/`, `data/` и `tools/`. Набор работает без CDN и сетевых запросов к GitHub для навигации по исходникам.

## Состав

| Мини-приложение | Источник | Статус |
|---|---|---|
| Digital Handbook Index | `docs/index.md` | primary |
| Offline Handbook Builder | `tools/build_offline.py` | tool |
| Governance Validator | `tools/validate_governance.py` | tool |
| Technique Catalogue | `data/technique-catalog.json` | docs |
| Readiness Records | `data/governance/readiness.json` | docs |

## Граница исполнения

Оболочка выполняет только поиск и навигацию по реестру: она открывает файлы/документы и копирует пути, но не запускает локальные команды и не подменяет существующие runtime/процессы. Все операции остаются за исходными инструментами.
