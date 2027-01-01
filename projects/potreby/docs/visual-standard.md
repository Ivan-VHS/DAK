# Potreby — визуальный и анимационный стандарт

Это краткая карта визуального контракта Potreby. Полная производственная версия всех 100 правил находится в `VISUAL_STANDARD_100_EXPANDED_V2.md`, а машинный реестр — в `../visual/standard.v2.json`. Исходная нумерация 1–100 сохранена; этот файл не является заменой полного стандарта.

## 1. Геометрия и пиксельная сетка

- Все бойцы, арены, HUD-элементы и VFX используют согласованные пропорции, pivots и одну целую пиксельную систему координат.
- Контуры, толщина линий, масштабы и anchors не должны случайно меняться между кадрами и масштабами камеры.
- Анимационные перемещения и hitbox transforms детерминированы; визуальное сглаживание не меняет gameplay coordinates.
- Различие всех пятнадцати бойцов должно читаться по силуэту, позе, крупным цветовым маркерам и движению даже без HUD; исходные жёлтая палитра Ивана и фиолетовая палитра Моры сохраняются.

## 2. Палитра и контраст

- Базовая оболочка Potreby: чёрный / белый / жёлтый.
- Иван использует жёлтую сигнатуру; Мора — отдельный фиолетовый акцент. Не сливать их в одну палитру.
- Цвета индексируются через палитры/роли, не размазываются случайными hex-значениями по игровым компонентам.
- Контраст текста, hit flash, guard state, damage state и подсветок должен оставаться читаемым на каждой арене.
- Цвет не является единственным носителем статуса: значимые сигналы также имеют форму, символ или движение.

## 3. Свет и тени

- Внутри одной арены направление ключевого света и опорные тени остаются согласованными.
- Персонаж визуально отделяется от фона; hit flash не должен уничтожать читаемость силуэта.
- Световые эффекты, дождь, пар, искры и неон подчиняются сцене, не перекрывая бойцов и тайминги.

## 4. Frame data и анимация

- Reaper simulation — источник времени боя: 60 логических тиков в секунду, состояния и переходы явные.
- Каждый приём хранит startup / active / recovery, damage, stun, range, costs, knockback и guard break.
- Спрайт-анимация синхронизируется с gameplay phases, но не управляет ими.
- Hitbox и hurtbox — отдельные данные от рисунка; необходимы debug overlays для покадрового просмотра.
- Повтор одинаковой последовательности мира и input packets должен давать одинаковый результат.

## 5. VFX и game feel

- Сохранять визуальную иерархию: обычный hit, block, counter/just guard, special/signature, arena event.
- У каждого эффекта есть понятное событие-триггер, длительность и уровень приоритета.
- Частицы и шейдерные акценты не перекрывают важные окна startup/active/recovery и HUD.
- Hitstop, shake и impact должны быть воспроизводимы по событию, а не по случайной задержке рендера.

## 6. HUD и интерфейс

- HP, timer, meter, combo, guard/stun и round state имеют устойчивые позиции и читаемую иерархию.
- Названия, кнопки и сообщения локализуются через ключи; строки не зашиваются в каждую UI-компоненту.
- Training mode обязан показывать frame/state, input history и hitbox/hurtbox overlays.
- Debug overlay отделён от обычной игры и включается явно.

## 7. Контентный и QA pipeline

- Имена ассетов стабильны, а sprite atlases собираются детерминированно.
- Автоматизация импорта должна проверять размеры, palette indexes, pivots, padding, frame count и naming.
- Visual regression снимает одинаковые позы/арены/HUD при фиксированных seed и tick; сравнение должно быть воспроизводимо.
- Утверждённые fighter/arena данные берутся из `data/*.v1.json`, арт-индекс — из `assets/fighters/fighter-art-index.json`; roster и базовые боевые параметры синхронизируются с Reaper tables.
- Сгенерированные строки workbook placeholder не являются финальным контентом.

## 8. Runtime rendering и atlas integrity

- Формат каждой atlas page объявляется явно: RGBA8 или INDEX8; все страницы одного texture-array set имеют одинаковые размеры, mip levels, alpha mode и pixel format.
- Для INDEX8 индекс читается nearest/texel-exact и лишь затем разрешается через palette ID кадра/спрайта. Нельзя билинейно фильтровать числовые индексы как RGB: это создаёт случайные цвета на границах. Палитра для прозрачных страниц хранит premultiplied RGBA.
- Pixel-art кадры используют nearest sampling; pixel-snap округляет только визуальную позицию anchor. Gameplay coordinates, Reaper ticks, hitboxes и camera state не подменяются округлёнными render coordinates.
- Linear RGBA sampling использует центры крайних texels кадра; mipmapped кадры помечаются mip-safe и упаковываются с edge extrusion на каждом уровне mip chain.
- Полная проверка atlas catalog и flattening animation clip timeline выполняются при загрузке/смене версии. На каждом кадре time-based track выбирает кадр по абсолютному Q16.16 времени, start timestamp, rate, loop mode и local-time offset; frame resolution не требует накопления current-frame state на CPU.
- GPU timeline — только выбор визуального кадра. Reaper сохраняет authority над 60 Hz phase/events, hit confirms, hitbox/hurtbox, collision, damage и root-motion acceptance. Для CPU fallback используется тот же immutable timeline catalog и детерминированный binary-search resolver.
- Полная проверка atlas catalog выполняется при загрузке/смене версии. На каждом кадре разрешение asset ID, сборка instance records и stable sort выполняются по заранее проверенным таблицам без аллокаций/локов.
- Opaque pass требует depth test/write; premultiplied translucent pass сортируется far-to-near и не пишет depth. При отсутствии depth buffer renderer обязан использовать painter-order path, не переупорядочивать прозрачные кадры ради батчинга.
- Regression набор фиксирует frame ID, palette, pivot, UV rectangle, sampler, blend mode, layer/depth и fallback state. Проверяются linear edge bleed, mip bleed, PMA halos, indexed palette seams, fractional camera motion и missing-page streaming.

## 9. Гейты перед объявлением art-complete

- Все 15 игровых бойцов имеют отдельные прозрачные SVG-атласы 4×4; каждый атлас содержит idle, punch, kick и guard по четыре кадра. Стиль стойки, направление удара, тип ноги, манера защиты и палитра различаются по персонажам. Портретный атлас остаётся отдельным ресурсом и не заменяет боевую анимацию.
- Для базовых действий каждого бойца существует frame-by-frame sequence; текущие 16 кадров покрывают idle/punch/kick/guard. Специальные приёмы, hit-reaction, knockdown, KO, intro/victory и полный move-by-move timing atlas остаются следующими animation clips.
- Для девяти арен есть отдельные foreground/background/parallax layers и единый lighting pass.
- Atlas build, palette validation, animation lint, frame-data validation и visual regression проходят автоматические проверки.
- Debug overlay показывает actual hit/hurt boxes поверх тех же кадров, что видит игрок.

## Источник

Полный исходный список 100 пунктов: `apps/potreby/visual/standard.v1.ru.md`. Развёрнутая производственная редакция: `VISUAL_STANDARD_100_EXPANDED_V2.md`; машинный реестр: `../visual/standard.v2.json`. Этот краткий индекс не заменяет детальные критерии приёмки и тесты.

## 0.4.0 portrait integration

- Fourteen Library fighter portraits are stored in a 4×4, row-major atlas; each tile is 64×64 and follows fighter IDs 1–14. Shcherbaty is playable as ID 15 with its own procedural art and does not claim an atlas portrait.
- Each portrait also exists as a standalone PNG crop with exact provenance in `assets/fighters/fighter-art-index.json`.
- Vera’s five-pose selection strip is reference art, not approved production frame data.
- Portraits must not be substituted for full-body animation, hurtboxes, hitboxes or turnaround sheets.
- Unnamed tiles from the broader 22-slot selection composition remain unassigned.
