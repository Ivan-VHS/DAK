# Potreby — файтинг для DAK

Potreby — самостоятельная файтинг-игра экосистемы DAK. Проект объединяет браузерный игровой режим в Mora и нативный Qt-host с общей предметной областью бойцов и боевых данных.

## Браузерный режим в Mora

Запуск из окна Mora открывает `apps/potreby/preview/playable-arena.html`.

- 15 выбираемых бойцов с индивидуальными SVG-анимационными атласами.
- 40 общих техник с индивидуальным mastery.
- CPU и локальный режим на двух игроков.
- Девять арен, hitboxes/hurtboxes, раунды, специальные приёмы, meter, pause/restart.
- Клавиатурное и сенсорное управление; офлайн-кэширование PWA.

Для локального просмотра из корня репозитория:

```sh
python3 -m http.server 8000
```

Откройте `http://localhost:8000/apps/potreby/preview/playable-arena.html` или запустите игру через Mora.

## Нативный игровой host

Нативная кампания находится в `projects/potreby/unpacked-source-v0.5.0/`. В ней предусмотрены 15 выбираемых бойцов, 15 архивных концептов, 22 арены, Arcade Story, локальный Versus, Training и Gallery. Сборочные инструкции и тесты находятся в README этой директории.

Qt-host на HopeYouRise предоставляет меню игры, выбор бойца, настройки отображения и управления, CPU-профиль, локальный бой, pause/results и replay theater с детерминированным воспроизведением. Логика боя работает с фиксированным шагом 60 Hz.

## Ростер, визуальные правила и ассеты

- `projects/potreby/data/fighters.v1.json` — основной ростер и боевые данные.
- `projects/potreby/data/arsenal.v1.json` — каталог 40 техник.
- `projects/potreby/assets/fighters/` — SVG-анимационные атласы бойцов.
- `projects/potreby/data/final-ray-zone.v1.json` и `arena-campaign.v1.json` — данные кампании.
- `visual/standard.v1.ru.md` — канонический стандарт из 100 визуальных правил.
- `visual/profile.v1.json` — машиночитаемый профиль рендера.

Профиль фиксирует логический холст 480×270, целочисленный масштаб 3×, бюджет палитры до 24 цветов на бойца, фон с насыщенностью 800‰, логику 60 Hz, один ключевой свет и читаемый HUD. Концепт-превью находятся в `projects/potreby/assets/sprites/characters/concept-atlas-2026-12/`.

## Границы интеграции

В Potreby не входят музыкальные, голосовые или звуковые модули. Аудиопроизводство и аудиоинструменты остаются в VentuSample.

В этой версии нет сетевого PvP. Браузерный host, нативная кампания и Reaper/C17 combat loop пока не используют одну общую authoritative simulation; это ограничение должно оставаться явным в релизной документации.

## Проверки визуального контракта

```sh
cmake -S . -B build -DDAK_BUILD_NATIVE_MORA=OFF -DDAK_ENABLE_SANITIZERS=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build --target dak_game_visual_contract_tests --parallel
ctest --test-dir build --output-on-failure -R dak-game-visual-contract
python -m unittest tests.test_potreby_visual_profile -v
```

При инициализированном pinned Reaper checkout также запускаются проверки:

```sh
PYTHONPATH=projects/reaper python -m reaper --check policy/specs/gaming/potreby_visual_standard.rpr
PYTHONPATH=projects/reaper python -m reaper --check policy/tests/potreby_visual_standard_v1.rpr
PYTHONPATH=projects/reaper python -m reaper policy/tests/potreby_visual_standard_v1.rpr
PYTHONPATH=projects/reaper python -m reaper --engine vm policy/tests/potreby_visual_standard_v1.rpr
```

Обе проверки Reaper должны завершаться сообщением `POTREBY_VISUAL_STANDARD_V1:PASS`.
