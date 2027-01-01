# HopeYouRise source provenance

This directory contains the HopeYouRise C17 game-runtime, combat-policy and
sprite-presentation code vendored for Potreby.

- Upstream repository: https://github.com/Ivan-VHS/Reaper
- Pinned upstream commit: 7e9274adf9e640d64cf07c048aad2afc80a6ea84
- License: Apache-2.0; see \`LICENSE\`.

## Vendored upstream files

- \`hyr/include/hyr/hyr.h\`
- \`hyr/src/hyr.c\`
- \`hyr/src/render.c\`
- \`hyr/include/hyr/audio.h\`
- \`hyr/src/audio.c\`
- \`hyr/tests/test_audio.c\`
- \`include/reaper/hope_you_rise_combat.h\`
- \`src/hope_you_rise_combat.c\`
- \`include/reaper/hope_you_rise_presentation.h\`
- \`src/hope_you_rise_presentation.c\`

The HYR world runtime, software renderer, real-time audio mixer, combat policy and presentation C
implementation are vendored from the pinned revision. The presentation header
contains a Potreby compatibility shim for \`HyrCombatFighterView\`,
\`HyrFacing\` and \`HYR_COMBAT_MAX_FIGHTERS\`, because the pinned upstream
presentation header referred to these names without the combat header exporting
their definitions. This shim makes the presentation ABI self-contained; it does
not change the renderer algorithm.

Potreby's adapters are separate:
- \`projects/potreby/src/hyr_ai.c\` maps HopeYouRise decisions into existing
  Potreby input events.
- \`projects/potreby/src/hyr_engine.c\` connects the HYR fixed-step clock,
  world/entity projection, broad-phase query, state hash and CPU/presentation
  renderers to Potreby snapshots.

The HYR world is a synchronized projection and host tick source. It is not a
second combat authority and must not be used to adjudicate hit confirmation,
damage, stun or round state.
