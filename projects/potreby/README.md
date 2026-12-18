# Potreby — канонический файтинг Duck

**Potreby — файтинг Duck.** Каноническая точка проекта — `projects/potreby/` в репозитории `Ivan-VHS/DAK`. Не создавай второй репозиторий и не переспрашивай, что такое Potreby или где он находится.

## Канон

- Играбельный ростер закрыт: **Иван и Мора**.
- Целевая игровая логика — Reaper `.rpr`, детерминированная симуляция на 60 тиков/с.
- Утверждённые данные: `data/fighters.v1.json` и `data/arenas.v1.json`.
- Девять арен: Factory Yard, Night Bridge, Arcade Hall, Harbor Crane, Underground Ring, Tower Rooftop, Neon Dock, 16-Bit Rooftop и Metro Depot.
- Визуальная система: чёрно-белая основа, жёлтый акцент Potreby и фиолетовый акцент Моры.
- Не превращать placeholder-имена из рабочих таблиц в бойцов.

## Что сохранено в source bundle 0.3.0

- C++20/X11 host-прототип с меню, Versus, Training, Gallery, результатом матча и проверками боевых механик.
- Reaper combat core: движение, startup/active/recovery, попадания, блок, hit/block stun, meter/stamina, combo scaling и hitstop.
- Раздельные данные Ивана/Моры, signature routes и уникальные пассивные механики.
- CPU AI и девятиступенчатая arcade route.
- Reaper acceptance tests и host-adapter contract.
- JSON-контент бойцов и девяти арен, документация, visual-standard checklist и roadmap.

Полный 28-файловый исходный комплект хранится прямо в Git: `projects/potreby/source-package-v0.3.0.tar.xz`. Recovery-копия также находится в ChatGPT Library: `/Potreby/Source 0.3.0`.

## Сборка

Из корня DAK:

```sh
tar -xJf projects/potreby/source-package-v0.3.0.tar.xz -C projects/potreby
cmake -S projects/potreby -B build/potreby -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/potreby --parallel
ctest --test-dir build/potreby --output-on-failure
```

Проверено на чистой распаковке архива: native build прошёл, CTest — **3/3**, self-test подтвердил `fighters=2`, `arenas=9`.

## Границы текущего билда

Две реализации пока разделены намеренно: `source/main.cpp` — рабочий тактический C++/X11-прототип; `reaper/source/` — целевое Reaper-ядро real-time боя. Reaper runtime tests написаны, но здесь не запускались, а симуляция ещё не подключена к нативным renderer/input adapters. GUI smoke проверен в Xvfb, но это не сертификация Duck desktop runtime.

Финальные пиксельные атласы, rollback netcode и сохранение кампании не готовы. Native host на данном этапе Linux/X11; Windows/macOS launch targets описаны в схеме и останутся needs-build, пока их не реализуют и не проверят.

Полный пользовательский стандарт `POTREBY_CANON_v1.md` остаётся нормативным. `docs/visual-standard.md` — инженерный контрольный конспект, а не замена оригинала.

## Продолжение разработки

Продолжай в `projects/potreby/` внутри DAK. Ростер — строго Ivan + Mora. Держи Reaper simulation отделённой от renderer/input до появления протестированного адаптера. Не добавляй audio-production модули или сторонние генераторы в игру.
