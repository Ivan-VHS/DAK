# Potreby — продуктовый канон

**Продукт:** Potreby  
**Жанр:** офлайн 2D fighting game, дуэль 1×1  
**Доставка:** native user-space app in DAK; текущий desktop host — Qt 6  
**Simulation:** deterministic fixed-step 60 Hz

## Pillars

1. **Readable combat.** Startup, active, recovery, guard, hitstun, blockstun, hitstop, pushback and round flow are explicit and testable.
2. **Deterministic authority.** Только Potreby combat core разрешает контакты, урон, состояние бойцов и результат раунда.
3. **Distinct roster.** Пятнадцать стабильных fighter IDs имеют отдельные определения и move slots.
4. **Offline-first.** Поддерживаемые формы матча — human-vs-CPU и local two-player. Network features не подразумеваются.
5. **Presentation separated from simulation.** HYR проецирует состояние и рисует; presentation timing не меняет авторитетный урон или replay state.
6. **Content integrity.** Static concept art, placeholder cells и unassigned portraits — референсы, а не production gameplay assets.

## Канонический ростер

Ivan, Mora, Kurt, Vita, R-01, Blop, Shadow, Skech, Vera, Leya, Marta, Nika, Boris, Max, Shcherbaty. Stable internal IDs находятся в `data/fighters.v1.json`, исполняемые определения — в `src/combat.c`.

## Match contract

- Два выбранных бойца; повторный выбор одного персонажа запрещён.
- 60 simulation ticks per second.
- Номинальный таймер раунда 99 секунд; best-of-three.
- Input bounded and sequence-checked.
- Move проходит startup, active и recovery.
- Guard, hit/block stun, hitstop, pushback и combo state — авторитетное поведение runtime.
- Seeded random streams воспроизводимы; replay CRC32 выявляет случайное повреждение файла, но не подмену или cheating.

## Presentation contract

Qt host владеет окном, клавиатурой и воспроизведением игровых голосов. HYR владеет fixed-step budget, entity projection, broad-phase diagnostics, world digest и software surface. HYR collision pair не является подтверждённым попаданием Potreby.

Portrait references и статичные pose concepts не заменяют покадровые анимации, sprite atlas metadata, feet-center pivots или visual regression fixtures.

## Content and release integrity

- Не назначать бойцов безымянным портретам или placeholder-строкам.
- В runtime нет soundtrack или audio-production suite.
- Встроены только 15 коротких game-specific voice clips.
- Девять arena records — metadata до подключения playable scenes.
- Online, rollback, ranked и spectator не входят в shipped feature set.
- Каждое release statement должно подтверждаться исходниками и успешным build/test run.
