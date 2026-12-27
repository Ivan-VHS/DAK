# Potreby — визуальный и анимационный стандарт

Это рабочая контрольная выжимка визуального стандарта Potreby. Канонический исходный документ на 100 правил `POTREBY_CANON_v1.md` остаётся исходным нормативным материалом; этот файл не заменяет его дословную версию и не изобретает отсутствующие числовые значения.

## 1. Геометрия и пиксельная сетка

- Все бойцы, арены, HUD-элементы и VFX используют согласованные пропорции, pivots и одну целую пиксельную систему координат.
- Контуры, толщина линий, масштабы и anchors не должны случайно меняться между кадрами и масштабами камеры.
- Анимационные перемещения и hitbox transforms детерминированы; визуальное сглаживание не меняет gameplay coordinates.
- Различие всех четырнадцати бойцов должно читаться по силуэту, позе, крупным цветовым маркерам и движению даже без HUD; исходные жёлтая палитра Ивана и фиолетовая палитра Моры сохраняются.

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

## 8. Гейты перед объявлением art-complete

- Все 14 именованных бойцов имеют зафиксированные портреты в `assets/fighters/fighters_atlas.png`; полноразмерные turnaround/silhouette sheets и полный набор основных состояний пока остаются отдельным гейтом.
- Для каждого удара существует frame-by-frame sprite sequence, связанный с move data.
- Для девяти арен есть отдельные foreground/background/parallax layers и единый lighting pass.
- Atlas build, palette validation, animation lint, frame-data validation и visual regression проходят автоматические проверки.
- Debug overlay показывает actual hit/hurt boxes поверх тех же кадров, что видит игрок.

## Источник

Пользовательский исходный стандарт: `POTREBY_CANON_v1.md` в материалах Potreby. Полная таблица из 100 пунктов должна оставаться нормативной и импортироваться сюда без потерь при доступе к исходному файлу. Текущая выжимка фиксирует подтверждённые принципы, а не подменяет этот документ.

## 0.4.0 portrait integration

- Fourteen named fighter portraits are stored in a 4×4, row-major atlas; each tile is 64×64 and follows fighter IDs 1–14.
- Each portrait also exists as a standalone PNG crop with exact provenance in `assets/fighters/fighter-art-index.json`.
- Vera’s five-pose selection strip is reference art, not approved production frame data.
- Portraits must not be substituted for full-body animation, hurtboxes, hitboxes or turnaround sheets.
- Unnamed tiles from the broader 22-slot selection composition remain unassigned.


## Figma 2027 native surface refinement

- Native screens use the verified POTREBY visual-bible palette: INK `#090A0C`, STEEL `#1B1D1F`, SIGNAL `#FFC714`, PAPER `#F2F2E8`, DANGER `#D42629`, ENERGY `#21B2C7`, and ARCANE `#7A52BF`.
- The title screen keeps the high-contrast arena identity, with a larger typographic hierarchy and layered native panels. Fighter-specific accents remain separate and gameplay-significant.
- The concept key art at `assets/visuals/potreby-arena-keyart.svg` is a reference/preview asset. It does not replace approved fighter sprites, hitbox data, frame sequences or arena gameplay layers.
- Native display fonts use available X11 core families with a safe fallback; no external font installation is required to launch the game.
