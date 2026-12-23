# Potreby — файтинг DAK

Potreby собирает два игровых host под одним продуктом.

## Игровой режим в Mora

Запуск из окна Mora открывает `preview/playable-arena.html`:
- 15 выбираемых бойцов с 15 индивидуальными SVG-анимационными атласами;
- 40 общих техник с индивидуальными mastery;
- CPU и локальный режим на двух игроков;
- девять арен, hitboxes/hurtboxes, раунды, специальные приёмы, meter, pause/restart;
- клавиатурное и сенсорное управление, офлайн-кэширование PWA.

Запуск из корня репозитория:

```sh
python3 -m http.server 8000
```

Откройте `http://localhost:8000/apps/potreby/preview/playable-arena.html` или запустите Potreby через Mora.

## Нативная тактическая кампания

Источник: `projects/potreby/unpacked-source-v0.5.0/`. Здесь 15 выбираемых бойцов, 15 архивных концептов, 22 арены, Arcade Story, локальный Versus, Training и Gallery.

Сборка и тесты описаны в `projects/potreby/unpacked-source-v0.5.0/README.md`.

## Политика офлайн-режимов Reaper

`policy/offline_profile.rpr` и `policy/offline_profile_tests.rpr` проверяют профиль локальной игры: Arcade, Local Versus, Training и Replay; ровно два боевых слота; 60 Гц; без удалённых участников и сетевой зависимости. Reaper остаётся слоем допуска и проверки, а C17 — единственным авторитетом симуляции. Подробности: `docs/OFFLINE_RPR_CONTRACT_V1.md`.

## Содержимое проекта

- `projects/potreby/data/fighters.v1.json` — основной ростер и move data.
- `projects/potreby/data/arsenal.v1.json` — 40 техник.
- `projects/potreby/assets/fighters/` — 15 SVG-анимационных атласов.
- `projects/potreby/data/final-ray-zone.v1.json` и `arena-campaign.v1.json` — расширение нативной кампании.
- `potreby-sw.js` — офлайн-кэш игрового интерфейса.

Аудиомодулей и сетевого PvP в этой интеграции нет. Браузерный, нативный и Reaper/C17 combat loops пока не используют общий authoritative simulation; эта граница задокументирована в `projects/potreby/docs/status.md`.
