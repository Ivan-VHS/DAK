# Workbook traceability

Source: `Fighting_Game_Design_48x272.xlsx` (48 sheets; workbook content inspected as supplied).

| Workbook area | Reaper implementation |
|---|---|
| `03_OnLive_Sim_Loop` | `potreby_engine.rpr`: deterministic 60 Hz simulation tick |
| `04_Turn_vs_RealTime` | Real-time frame combat, startup/active/recovery and hitstop |
| `05_State_Machine` | `idle`, `walk`, `block`, `attack`, `hitstun`, `blockstun`, `ko` |
| `06_Input_3Button_Map` | Three action buttons plus directional movement and guard |
| `16_Fighter_Roster` | Two canonical fighters only: Ivan and Mora. Placeholder roster rows are not promoted into canon |
| `17_Fighter_FrameData` | Move startup, active, recovery and damage rows |
| `18_Fighter_Hitboxes`, `19_Fighter_Hurtboxes` | Range-based 2D-plane contact approximation; exact sprite boxes await art assets |
| `20_Fighter_Combos` | Combo scaling in the engine; authored string routes remain an expansion item |
| `21_Fighter_Specials` | Two authored specials: Ivan — Yellow Line; Mora — Violet Shift |
| `23_Arcade_9_Levels` | Nine-stage route and opponent progression |
| `25_AI_Behavior_Tree`, `26_AI_Prediction_Model` | Deterministic CPU policy with three difficulty levels |
| `29_Arenas_Catalog`, `30_Arena_Hazards`, `31_Arena_Lighting` | Nine named arena records; hazard/lighting host effects are not yet simulated |
| `42_QA_Test_Cases`, `43_Regression_Matrix` | Executable Reaper acceptance tests for core combat contracts |
| `46_SaveData_Schema`, `47_Modding_API_Hooks`, `48_Release_Checklist` | Reserved integration boundary; not presented as implemented |

## Explicit data-quality caveat

A number of workbook cells are template values rather than production design decisions. Examples include `Имя Бойца_001`, `Название Комбо_001`, `Условие_001`, `Зона Тела_001`, and generic pipeline notes. These were not promoted into game content. Ivan and Mora are the only approved fighter identities. Move tuning in `potreby_data.rpr` is an explicit test baseline, not a balance value recovered from placeholder cells.
