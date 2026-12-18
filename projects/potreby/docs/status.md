# Potreby status — 0.4.0

- Канонический проект: `projects/potreby/` в `Ivan-VHS/DAK`.
- Ростер: Иван, Мора, Щербатый (GAPJACK).
- Девять канонических арен сохранены.
- Щербатый добавлен в native C++ roster, character select, Gallery, Training и story opponent rotation; для него создан процедурный силуэт.
- Row Ledger: повторённое противником действие в соседних клетках помечает следующую клетку как украденную; текущий clash не переписывается.
- Pickpocket Guard: успешный ближний блок отражает 12 HP; Just Guard counter — 130.
- Плод упущения (`KPGPK`): +12% native damage и guard-break; Reaper move заявлен как guard-break и похищает до 8 meter при попадании.
- Reaper roster, stats, special move, meter theft и arcade opponent rotation обновлены для трёх бойцов.
- Native C++ Release build: PASS.
- CTest: 3/3 PASS.
- Native self-test: PASS; fighters=3, arenas=9.
- Reaper runtime tests: authored, execution requires the Reaper reference runtime.
- Source delivery: `source-package-v0.4.0.tar.xz`; пакет 0.3.0 сохранён как прежний recovery snapshot.

## Границы интеграции

Native host и Reaper real-time simulation пока остаются раздельными до реализации и проверки renderer/input adapter. Финальный sprite atlas, online rollback, campaign persistence и non-Linux native targets не объявляются готовыми.
