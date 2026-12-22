# Potreby ↔ HopeYouRise technology adapter v1

## Integrated technology

Potreby vendors the bounded HopeYouRise C17 combat-decision policy from Reaper and exposes it through \`potreby/hyr_ai.h\`. It is an optional local CPU decision source, not a replacement for Potreby's combat resolver.

The policy contributes deterministic Q16.16 distance evaluation, threat-telegraph response, recovery punish selection, anti-repeat memory, match-generation/step guards and three styles: Aggressor, Duelist and Breaker.

The upstream source is pinned to Reaper commit \`dbb58c87842de138f8ffad817e0806491649899b\` and distributed under Apache-2.0. The original source files, license and provenance are stored in \`vendor/hope_you_rise/\`.

## Ownership and fixed-step flow

Potreby remains authoritative for the 60 Hz clock and hitstop; fighter positions and state; hitboxes, hurtboxes and pushboxes; collision/contact outcome; damage, stun, pushback, rounds, input-buffer acceptance and replay data.

HopeYouRise proposes one action per Potreby host step. The adapter converts it to the existing six-button input mask and optionally submits it through \`potreby_match_submit_input()\`. No second world is created, no second clock advances, and contact is never adjudicated by the AI.

Example:

\`\`\`c
PotrebyHyrAiAgent cpu;
PotrebyHyrAiDecision decision;
uint64_t input_sequence = 1U;

potreby_hyr_ai_init(&cpu, 1U, POTREBY_HYR_AI_STYLE_DUELIST);
if (potreby_hyr_ai_submit(&match, &cpu, input_sequence++, &decision) ==
        POTREBY_HYR_AI_OK) {
    /* Record the accepted ordinary Potreby input in the existing replay stream. */
}
\`\`\`

Reset an agent at a new match boundary. Its first decision binds it to the match seed; duplicate and stale step evaluations are rejected. Agent memory is committed only after Potreby's normal input queue accepts the command.

## Conservative action mapping

- Approach, strafe and backstep use existing left/right inputs.
- Dodge is directional movement only; it gives no invulnerability frames.
- Slide is disabled because Potreby has no slide posture.
- Block uses the existing Guard button.
- Feint currently maps to no input; there is no feint state.
- Light/heavy/ability map to existing Light/Heavy/Special.
- Potreby v1 has no stamina or separate super meter. Policy availability values add no hidden gameplay resource or cost.

## Presentation mapping

HopeYouRise animation semantics are mapped to AXIS-7 and LOOM-3 and the existing DAK Animation/Render APIs.

- **AXIS-7:** five-plate precession, mineral-plate shear, offset-axis resonance and incomplete rotating-polyhedron guard.
- **LOOM-3:** torus-knot phase cycle, ribbon snap, loop collapse, tri-prism refraction and folded interference-cage guard.

This is semantic authoring metadata. Raster atlases and animation clips are not part of this increment and remain a separate content-production gate.

## Offline boundary

The adapter does not perform file, process, network, window, device or privileged operations. No matchmaking, server, online rollback or remote AI is introduced. The host calls the adapter at the proper Potreby step and records accepted AI-generated inputs through the existing replay API.

## Build and verification

\`\`\`sh
cmake -S projects/potreby -B build/potreby -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/potreby --target dak_potreby_combat dak_potreby_hyr_ai_tests potreby-package --parallel
ctest --test-dir build/potreby --output-on-failure -R "dak-potreby"
python -m unittest discover -s projects/potreby/tests -p 'test_potreby_hyr_adapter.py' -v
\`\`\`

Reaper policy contract: \`projects/potreby/reaper/hyr_technology_adapter.rpr\`.
