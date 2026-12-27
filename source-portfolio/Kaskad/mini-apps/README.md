# Kaskad Research Desk

Мини-приложения для проверки, навигации и публикации математических исследований.

Контейнер объединяет **7 мини-приложений** из `Ivan-VHS/Kaskad`. Ни один исходник не переносится и не дублируется.

## Запуск

```sh
python -m http.server 4170 --directory mini-apps
```

Откройте http://127.0.0.1:4170/. Работает локально, без CDN.

## Каталог

| Мини-приложение | Источник | Статус |
|---|---|---|
| Research Workbench | `native/research_workbench/src` | partial |
| Research Search | `native/research_search/src/main.c` | partial |
| K3 Desktop | `desktop/kaskad_desktop.py` | primary |
| Foundation Validator | `scripts/validate-foundation.mjs` | tool |
| Framework Mathematics | `scripts/validate-framework-mathematics.mjs` | tool |
| K3 Claim Graph | `scripts/validate_k3_claim_graph.py` | tool |
| Book Edition Validator | `scripts/validate-book-edition.mjs` | tool |

## Ограничения

Браузерная оболочка — навигация по инструментам, а не исполнитель команд. Она показывает исходники и копирует пути; запуск происходит через исходный host/CLI с прежними требованиями, тестами и разрешениями.
