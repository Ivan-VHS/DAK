# ПОТРЕБЫ — Combo Arena (Prototype 01)

Offline browser prototype. Open `Potreby_Combo_Arena.html` in a current desktop or mobile browser. No install, server, account, or network connection is required.

## Core rule

- Exactly **three combat actions**: `A` = Удар, `S` = Финт, `D` = Блок.
- Exactly **eight cells** form one round sequence. Each cell stores one of the three actions.
- A round starts only when all eight cells are filled.
- Click the three large action buttons or press `A`, `S`, `D`. `Backspace` removes the last cell. `Enter` starts a full sequence.
- Undo and Clear are editing utilities, not additional combat actions.

## Matchup rules

| Player | Opponent | Result |
|---|---|---|
| A | S | A hits for 14 |
| S | A | A interrupts S; player takes 14 |
| S | D | S bypasses block for 11 |
| D | S | S bypasses block; player takes 11 |
| D | A | D blocks and counters for 12 |
| A | D | A is blocked and countered; player takes 12 |
| A | A | Clash; both take 4 |
| S | S | No damage |
| D | D | No damage |

## Recognized combo patterns

Only one primary combo bonus is awarded per side, using this priority order:

1. `A-S-A-D-A-S-S-A` — **Каскадный разлом**, +22 damage.
2. `A-S-A` — **Алый обман**, +10 damage.
3. `S-A-S` — **Фантомный шаг**, +12 damage.
4. `D-A-D` — **Железный ответ**, +13 damage.
5. `S-S-D` or `D-S-S` — **Ложный ритм**, +8 damage.
6. Three or more consecutive `A` — **Шквал ударов**, +7 damage.
7. Three or more consecutive `D` — **Непробиваемая стена**, +4 damage.
8. All three actions used — **Три грани**, +5 damage.

The rival uses the same action set and combo resolver as the player. The rival's eight actions are hidden until each exchange resolves.

## Round flow

- Both fighters start each round with 100 HP.
- The eight action pairs resolve in order. A knockout may end the exchange sequence early.
- Combo bonuses are then applied, provided the target is still standing.
- Higher remaining HP wins the round; equal HP is broken by damage dealt; exact parity is a drawn round.
- The match is first to two round wins. A tied score after round three triggers overtime.

All damage numbers are prototype tuning values and need playtesting. They are not final competitive balance values.
