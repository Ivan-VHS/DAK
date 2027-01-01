# Управление

## Native tactical prototype (current host)

| Экран | Управление |
|---|---|
| Главное меню | `1` Arcade, `2` Local Versus, `3` Training, `4` Gallery, `5` Watch Last Local Replay, `Esc` Exit |
| Fighter / arena select | `A` Ivan, `D` Mora для P1; `J` Ivan, `L` Mora для P2; `W/S` арена; `1/2/3` уровень CPU; `Tab` day/night; `Enter` подтвердить |
| Tactical plan — P1 | `Z` Punch, `X` Kick, `C` Guard, `Space` Fake-Out |
| Tactical plan — P2 | `N` Punch, `M` Kick, `,` Guard, `.` Fake-Out |
| Tactical plan | `Enter` resolve, `Backspace` удалить последний ввод, `Esc` назад |
| Fight / Result | `Esc` pause/resume; `Enter` continue/rematch; replay result: `Enter` replay again |

Старый native-прототип планирует до 10 вводов и разрешает их за 8 клеток. Это отдельный tactical ruleset, не Reaper real-time ruleset.

## Reaper action simulation

Host sends one packet per logical tick: `[horizontal_axis, guard_held, button_edge]`.

- `horizontal_axis`: `-1`, `0`, `1`.
- `guard_held`: `false`, `true`.
- `button_edge`: `0` none, `1` light, `2` heavy, `3` fighter special.

`button_edge` is emitted on press only; the host sends `0` on following ticks until a new press. Guard is a held state. Sample rate: fixed 60 Hz.

## Offline contract

All listed native modes run locally. The game has no sign-in, matchmaking, cloud save, remote asset fetch, or online dependency. Player 2 uses the same device and local input.
