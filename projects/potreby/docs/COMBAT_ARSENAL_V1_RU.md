# Каталог 40 боевых техник Potreby

## Содержание

data/arsenal.v1.json содержит 40 документированных техник и 40 source profiles для канонического ростера из 15 выбираемых бойцов. Это общий боевой инструментарий, а не дополнительные игровые персонажи: source profile IDs не создают слоты выбора и не добавляют партнёров/дуэты.

Политика каталога:

- каждый из 15 игровых бойцов наследует доступ ко всем 40 техникам;
- мастерство и баланс остаются индивидуальными для бойца;
- бонусы имеют ограничения, у каждой сильной механики должны быть recovery/counterplay окна;
- source profiles описывают происхождение/семейство/намерение техники, но не являются исполняемым move-code.

## Runtime boundary

В текущем C17 match runtime реализованы базовые действия и move-state contract: light, heavy, special, guard, hit/block stun, collision, damage, round progression and replay. Каталог из 40 техник пока является design/content contract. Он не должен трактоваться как доказательство готовых throw/grapple, parry, phase, trap, rail, meter, wall-splat или других специализированных mechanics.

Каждую механику следует включать отдельно: define deterministic frame-data, input admission, hit/hurt geometry, resource costs, recovery/counterplay, replay serialization, balance bounds and C17 tests. Reaper может проверять policy/event contracts, но не заменяет combat authority.

## Проверка и упаковка

CMake проверяет schema ID, 40 technique entries, 40 source profiles и selectable roster count 15. Пакет включает data/arsenal.v1.json и schemas/arsenal.v1.schema.json для runtime/authoring tools.
