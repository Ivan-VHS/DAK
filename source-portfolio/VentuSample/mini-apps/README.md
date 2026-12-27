# Ventu Crate Kit

Мини-приложения для аудио-производства, контроля и интеграций.

В приложение собрано **6 мини-приложений** этого репозитория. Их исходники и runtime остаются на своих местах.

## Запуск оболочки

```sh
python -m http.server 4170 --directory mini-apps
```

Откройте http://127.0.0.1:4170/. Работает локально, без CDN и внешних библиотек.

## Состав

| Мини-приложение | Источник | Статус |
|---|---|---|
| Main Window | `src/mainwindow.cpp` | primary |
| CineForge | `src/cineforge_window.cpp` | partial |
| Audio Suite | `src/audio_suite.cpp` | partial |
| REAPER Track Health | `integrations/cockos-reaper/Kora_Track_Health.lua` | tool |
| REAPER Marker Report | `integrations/cockos-reaper/Kora_Marker_Region_Report.lua` | tool |
| Project Quality | `src/project_quality.cpp` | tool |

## Граница исполнения

Оболочка — каталог и навигатор: поиск, фильтры, карточки, переход к исходнику и копирование пути. Она не исполняет локальный код и не обходит ограничения host/CLI. Подробности запуска и права остаются определёнными исходным инструментом.
