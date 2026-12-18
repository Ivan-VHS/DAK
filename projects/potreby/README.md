# Potreby — канонический файтинг Duck

**Potreby — это файтинг Duck.** Канонический проект находится здесь: `projects/potreby/` в репозитории `Ivan-VHS/DAK`. Это основной адрес проекта для всех последующих изменений. Не создавать второй Potreby-репозиторий и не спрашивать заново, что это за игра или где она находится.

## Канон проекта

- **Играбельный ростер закрыт:** только Иван и Мора. Любые другие имена из старых экспериментов и шаблонных таблиц не являются бойцами Potreby.
- **Основная игровая логика пишется на Reaper:** исходники `.rpr` в `reaper/source/`; боевой мир детерминирован и рассчитан на 60 логических тиков в секунду.
- **Единый справочник контента:** `data/fighters.v1.json` и `data/arenas.v1.json`.
- **Девять канонических арен:** Двор Завода, Ночной Мост, Зал Аркад, Портовый Кран, Подземный Ринг, Крыша Башни, Неоновый Док, Крыша 16-Бит, Метро Депо.
- **Визуальная система:** чёрно-белая основа с жёлтым акцентом Potreby и отдельным фиолетовым акцентом Моры; полный контрольный конспект находится в `docs/visual-standard.md`.
- Не переносить в игру сгенерированные строки вида `Имя Бойца_001`, случайные числовые параметры таблиц и неподтверждённые ростеры.

## Что уже входит

| Контур | Содержимое | Состояние |
|---|---|---|
| Reaper combat core | Состояния бойцов, движение, startup/active/recovery, попадание, блок, stun, meter/stamina, combo scaling, hitstop | Исходники собраны; Reaper acceptance tests подготовлены, но ещё не запускались в этом окружении |
| Бойцы | Иван: rhythm/counter pressure, `Yellow Line`; Мора: phase-shift/control, `Violet Shift`, отражение блока | Зафиксированы в данных Reaper и JSON; баланс — стартовый playtest baseline |
| CPU | Три уровня сложности и выбор действий по расстоянию/состоянию | Реализован в `reaper/source/potreby_ai.rpr` |
| Arcade | Девять уровней, сложность и награда растут; соперник всегда второй канонический боец | Реализовано в `reaper/source/potreby_arcade.rpr` |
| Native tactical prototype | Старый тактический режим «10 вводов / 8 клеток», меню, Versus, Training, Gallery, сохранение результата и X11-графика | Собирается на C++20; 3/3 локальных тестов проходят |
| Mora / Duck registry | Запись Games-категории и ограниченный QProcess launcher внутри пакета | Подготовлено к добавлению в реестр DAK в этом изменении |

**Важно о двух реализациях боя:** `reaper/` — целевая real-time логика игры. `source/main.cpp` — восстановленный тактический playable-прототип, который помогает сохранить работающий экранный контур и старую механику. Он пока не вызывает Reaper runtime. Не выдавать их за одну уже соединённую реализацию: связывание Reaper simulation с native renderer/input — отдельный integration gate.

## Сборка native-прототипа

Требуются CMake 3.20+, компилятор C++20 и X11 development headers.

```sh
cmake -S projects/potreby -B build/potreby -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/potreby --parallel
ctest --test-dir build/potreby --output-on-failure
```

Выходной файл: `projects/potreby/release/bin/potreby`.

Проверки без запуска графического окна:

```sh
projects/potreby/release/bin/potreby --self-test
projects/potreby/release/bin/potreby --version
```

## Reaper acceptance tests

При наличии установленного reference runtime Reaper из `projects/reaper`:

```sh
cd projects/potreby/reaper
./run_tests.sh
```

В текущем рабочем окружении модуль `reaper` не установлен, поэтому эти тесты сохранены в репозитории, но их выполнение ещё не подтверждено. Не считать их прошедшими до запуска в штатном Reaper runtime.

## Структура

```text
projects/potreby/
  project.json                # неизменяемая идентичность, границы и source-of-truth
  data/                       # утверждённый ростер и арены
  source/main.cpp             # native tactical prototype / X11 host
  reaper/source/              # основной Reaper game core
  reaper/tests/               # Reaper acceptance tests
  reaper/docs/                # runtime/host contracts and workbook map
  assets/                     # asset pipeline requirements; финальные спрайты ещё не импортированы
  docs/                       # визуальный стандарт, история сборки, статус, roadmap
```

## Правила продолжения

При работе с Potreby начинать с этого README и `project.json`, проверять существующие исходники и вносить изменения в этот проект внутри DAK. Ростер остаётся `Ivan + Mora`, если пользователь явно не изменит это решение. Не добавлять внешние аудио-инструменты/генераторы в Potreby; игра может только получать звуковые события через отдельный host adapter. Не заявлять о готовых спрайтах, онлайн-схватках, rollback, рейтинге или полном real-time GUI, пока эти контуры реально не реализованы и не протестированы.