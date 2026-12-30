# Potreby — Final Ray Zone

## Интеграция

Final Ray Zone — отдельное расширение для локального офлайн-файтинга Potreby 1×1. Девять существующих арен сохраняют прежние идентификаторы и порядок. За ними добавлены тринадцать этапов, так что Arcade-маршрут нативной сборки теперь содержит 22 дуэли.

## Арены

| № | Арена | Визуальный мотив | Сценический финишер |
|---:|---|---|---|
| 10 | POTREBY - SUBURB ZERO | suburb | PLAYGROUND COLLAPSE |
| 11 | MARKET DISTRICT | market | STALL BREAK |
| 12 | FACTORY HALT | industrial | FURNACE DROP |
| 13 | RAILWAY END | railway | LAST DEPARTURE |
| 14 | RIVER FREEZE | winter | ICE FRACTURE |
| 15 | MUSEUM OF TIME | museum | HOURGLASS BREAK |
| 16 | TV TOWER | broadcast | SIGNAL CRASH |
| 17 | ARCHIVE 404 | archive | INDEX FAILURE |
| 18 | SLEEPING CITY | snow-city | SILENT RUN |
| 19 | MIRROR ZONE | mirror | DOUBLE IMAGE |
| 20 | MEMORY PLANT | memory | CORE RELEASE |
| 21 | THE FINAL BLOCK | ruins | BLOCK FALL |
| 22 | THE LAST RAY | eclipse | THE LAST LIGHT |

Каждый фон построен процедурно в X11-host и имеет собственную палитру, силуэт и landmark-геометрию. Исходный постер `Постер пиксельного файтинга «Последний луч».png` остаётся в библиотеке как справочный концепт; он не подменяет игровую сцену и не выдаётся за скриншот из runtime.

## Управление

В Fighter Select используются существующие клавиши `[` и `]` для циклического выбора арены. Arcade продолжает маршрут после девяти исходных этапов в Final Ray Zone и завершается после The Last Ray.

## Баланс и сетевые ограничения

Это офлайн-игра 1×1. Изменение не добавляет matchmaking, серверы или сетевой режим. Аренные landmark-объекты декоративны: никаких случайных попаданий, неотражаемого урона или скрытых hazards не вводится. Правила столкновений остаются частью существующей симуляции.

## Импорт библиотеки

- `fighter-sprite-atlas-1.png` — 15 исходных силуэтов/поз из пользовательского листа, сетка 5×3.
- `fighter-sprite-atlas-2.png` — 15 дополнительных концептов, сетка 5×3.
- `fighters_atlas.png` — исторический портретный атлас 14×64 px tiles, сохранён для портретного fallback.
- Атласы являются presentation assets: один pose на персонажа, без полного набора кадров атак, блоков, hurtbox/hitbox и cancel windows.
- `source-sheets/` хранит исходные пользовательские листы. Производственные кадры анимации и frame-data из этих изображений автоматически не выводятся.

Музыка и WAV/SFX библиотеки не импортируются: у Potreby нет аудиомодуля в составе этого изменения. PONDL side-scroller cross-over и beat-'em-up доска остаются архивными референсами, не игровым контентом Potreby 1×1.
