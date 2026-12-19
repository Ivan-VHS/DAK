# Potreby — файтинг Duck

Potreby 0.5.0 — тактический 2D-файтинг Duck с 15 разблокированными бойцами, девятью аренами, нативным C++20/X11 host и детерминированным Reaper-ядром с логическим тиком 60 Hz. Каноническая точка проекта: `projects/potreby/` в `Ivan-VHS/DAK`.

## Полный ростер 0.5.0

В игру включены все 14 именованных персонажей из `/Potreby/Character Art` и сохранён уже реализованный в проекте пятнадцатый персонаж — Щербатый (GAPJACK). Никаких слотов выбора или блокировок для этих бойцов не осталось.

| # | Боец | Архетип | Фирменный приём |
|---:|---|---|---|
| 1 | Иван (Ivan) | контр-боксёр / давление | Yellow Line (`PKP`) |
| 2 | Мора (Mora) | уклонение / контроль | Mora Shift (`KPGK`) |
| 3 | Курт (Kurt) | технический / финты | Glass Break (`PPKK`) |
| 4 | Вита (Vita) | броня / контр-защита | Blue Sentinel (`KKPG`) |
| 5 | R-01 | тяжёлый / механический зонер | Iron Pulse (`PGGKP`) |
| 6 | Блоп (Blop) | сила / бrawler | Gold Rush (`KKK`) |
| 7 | Тень (Shadow) | уклонение / засада | Void Step (`GGPK`) |
| 8 | Скеч (Skech) | трюк / нарушение дистанции | Ink Trap (`GPK`) |
| 9 | Вера (Vera) | контр / Just Guard | Clean Answer (`PKGK`) |
| 10 | Лея (Leia) | мобильность / смена угла | Sidewind (`KPK`) |
| 11 | Марта (Marta) | давление / комбо | Red Circuit (`PKKG`) |
| 12 | Ника (Nika) | средняя дистанция / наказание промахов | Silent Edge (`KGP`) |
| 13 | Борис (Boris) | тяжёлый / выносливость | Last Sip (`PPGK`) |
| 14 | Макс (Max) | rushdown / mix-up | Pink Mirage (`KKPGK`) |
| 15 | Щербатый (Shcherbaty / GAPJACK) | контр-вор / ловушка | Lost Fruit (`KPGPK`) |

### Щербатый / GAPJACK

Сохранён как оригинальный персонаж из текущей ветки проекта, не подменяя библиотечных бойцов. **Рядовой долг (Row Ledger)**: повтор атаки в соседней ячейке крадёт следующий ход противника, не отменяя уже начатый удар. **Карманный блок (Pickpocket Guard)** отражает 12 урона на короткой дистанции. **Плод упущения** пробивает защиту, усиливает урон на 12%; Reaper runtime при попадании похищает до 8 единиц meter. Для Щербатого предусмотрен процедурный портрет и полноразмерный силуэт; библиотечный атлас остаётся исходным 4×4 с 14 подтверждёнными портретами.

## Игровые улучшения

- Сетка выбора и галерея перестроены под 15 бойцов (5×3); вертикальная навигация соответствует новой сетке.
- Для каждого бойца сохранены отдельные характеристики, сигнатура и comeback-route; ростер валидируется по стабильным ID.
- Shcherbaty получил отдельные Row Ledger, Pickpocket Guard и guard-break super; эти механики покрыты native self-test и Reaper acceptance tests.
- Нативный CPU/эффекты используют PCG32 с фиксированным seed; seed записывается в match trace для повторяемой диагностики.
- 9 арен и существующие механики Иван/Мора сохранены.

## Сборка и проверка

```sh
tar -xJf projects/potreby/source-package-v0.5.0.tar.xz -C projects/potreby
cmake -S projects/potreby -B build/potreby -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/potreby --parallel
ctest --test-dir build/potreby --output-on-failure
projects/potreby/release/bin/potreby --self-test
```

Требуются CMake 3.20+, C++20, X11 и libpng. На локальной чистой сборке v0.5.0 результаты записываются после фактического прогона; Reaper acceptance tests требуют установленного reference runtime.

## Честные границы

Reaper combat simulation выполняется с логическим тиком 60 Hz; нативный X11 host остаётся отдельным tactical presentation/input adapter, а не доказательством завершённой непрерывной rollback-сессии. Пакет включает воспроизводимый seed, но production rollback netcode, полный replay playback/rollback, zero-allocation hot loop, скомпилированный Reaper DSL bytecode pipeline, финальные full-body spritesheets и Duck shell association/atomic updater остаются отдельными release gates. Без runtime/host проверки эти возможности не объявляются готовыми. Безымянные 14 портретов с board «Roster 22» остаются нераспределёнными и не добавляются под вымышленными именами.
