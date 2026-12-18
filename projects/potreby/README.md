# Potreby — канонический файтинг Duck

**Potreby — файтинг Duck.** Каноническая точка проекта — `projects/potreby/` в репозитории `Ivan-VHS/DAK`. Не создавай второй репозиторий и не переспрашивай, что такое Potreby или где он находится.

## Канон

- Играбельный ростер закрыт: **Иван и Мора**.
- Основная боевая логика — Reaper `.rpr`, детерминированная симуляция на 60 тиков/с.
- Утверждённые данные бойцов и арен — `data/fighters.v1.json` и `data/arenas.v1.json`.
- Девять арен: Factory Yard, Night Bridge, Arcade Hall, Harbor Crane, Underground Ring, Tower Rooftop, Neon Dock, 16-Bit Rooftop и Metro Depot.
- Базовая идентичность: чёрно-белая система с жёлтым акцентом Potreby и фиолетовым акцентом Моры.
- Не использовать placeholder-имена из рабочих таблиц в игровом ростере.

## Что сохранено

- Reaper combat core: движение, startup/active/recovery, блок, hit/block stun, meter/stamina, combo scaling и hitstop.
- Раздельные данные Ивана/Моры, signature routes и пассивные механики.
- CPU AI и девятиступенчатая arcade route.
- Восстановленный C++20/X11 тактический host: меню, Versus, Training, Gallery, профили и детерминированные проверки. Это работающий прототип презентации, а не финальная real-time боёвка.
- Запись в каталоге приложений Mora/Duck: Games-категория и ограниченный QProcess запуск только по инициативе пользователя.

## Расположение исходников

Текущий Git-branch содержит project identity, контентные JSON, документацию и интеграцию реестров. Полный исходный снимок **Potreby 0.3.0** (28 текстовых файлов, включая C++20 host, Reaper `.rpr`-модули и тесты) выдан отдельно ZIP-вложением и архивирован в ChatGPT Library: `/Potreby/Source 0.3.0`. ZIP пока не зеркалирован пофайлово в Git tree. Перед сборкой импортируй его по инструкции в `BOOTSTRAP.md`.

## Сборка native-прототипа

После импорта ZIP из корня DAK:

```sh
unzip Potreby_0.3.0_source.zip -d projects/potreby
cmake -S projects/potreby -B build/potreby -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/potreby --parallel
ctest --test-dir build/potreby --output-on-failure
```

В локальном рабочем окружении сборка прошла, CTest — **3/3**. Бинарник не включён в исходный архив.

## Важные границы

Reaper acceptance tests подготовлены, но ещё не были запущены штатным Reaper runtime. Reaper-симуляция пока не соединена с нативными рендерером и вводом. X11 host пока использует прототипную графику; финальные спрайт-атласы, rollback netcode и сохранение кампании не готовы. Текущая сборка проверена в Linux/X11, но это не сертификация Duck desktop runtime.

Полный пользовательский стандарт из `POTREBY_CANON_v1.md` остаётся нормативным; `docs/visual-standard.md` содержит его инженерный контрольный конспект, а не подменяет исходный документ.

## Правила продолжения

Продолжай изменения в `projects/potreby/` внутри DAK. Не расширяй ростер без прямого решения пользователя. Не смешивай Reaper simulation и host-rendering, пока не реализован и не протестирован адаптер. Не добавляй аудио-production инструменты/модули в Potreby.
