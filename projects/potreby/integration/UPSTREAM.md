# HopeYouRise v1 source provenance

Potreby vendors the bounded HopeYouRise v1 presentation leaf from the finalized
Reaper v1 merge commit:

- Repository: https://github.com/Ivan-VHS/Reaper
- Commit: d40cdf697ecd63b4204ced4020289ef870442be5
- Presentation PR: https://github.com/Ivan-VHS/Reaper/pull/914
- Contract: \`hope-you-rise.presentation/v1\`
- Vendored combat-view ABI: \`hope-you-rise.combat/v1\`

Pinned source blobs:

| Upstream path | Blob SHA-1 |
|---|---|
| \`include/reaper/hope_you_rise_combat.h\` | \`33ef271d579dfccf5dbd0030b4c926032900b220\` |
| \`include/reaper/hope_you_rise_presentation.h\` | \`3008052e34bb0d5a2a04682a1cfc39bfe170fdc6\` |
| \`src/hope_you_rise_presentation.c\` | \`e2ce2935a5b741c0f46a7254cbbcd778fa64bae6\` |

Only the v1 presentation leaf is compiled into Potreby. The separate HopeYouRise
combat world/kernel is deliberately not instantiated: Potreby's C17 60 Hz match
simulation remains the single authority for position, input, hitboxes, damage,
round state and replay determinism.

The renderer is a caller-owned-buffer CPU leaf. It has no filesystem, network,
audio, window, device or allocation side effects. Potreby supplies decoded
straight-alpha ARGB8888 atlases and a destination surface. Real native-host
presentation and SVG atlas decoding remain separate integration gates.

Do not silently replace these pinned files with the newer HYR v3 branch: that
branch changes its public world and fighter types and is not yet release-qualified
for this v1 consumer.
