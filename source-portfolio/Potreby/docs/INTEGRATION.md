# Canvas 2D integration

This adapter is engine-agnostic at the data-contract level and currently ships a Canvas 2D renderer. It does not assume how Potreby handles physics, health, hitboxes, networking, or input polling.

## 1. Final asset layout

Once the production atlas is drawn and packed, place it at `assets/sprites/potreby-atlas-8k.png`, populate `content/atlas-manifest.template.json` with exact frame rectangles, and rename that file to `potreby.atlas.json` if desired.

Every animation references frame IDs from the top-level `frames` map. Rectangles use source-image pixels. Pivots default to `(0.5, 1.0)` (center-bottom) and can be overridden per frame.

## 2. Load once

```js
import { SpriteAtlas, FighterRuntime } from "./src/index.js";
import roster from "./content/roster.json" with { type: "json" };

const atlas = await SpriteAtlas.load({
  manifestUrl: "/game/assets/potreby.atlas.json"
});

const character = roster.characters.find((entry) => entry.id === "fighter-01");
const fighter = new FighterRuntime({
  atlas,
  characterId: character.id,
  combos: character.combos
});
```

The JSON import attribute syntax above is supported by modern browsers and current Node versions. Alternatively, fetch `roster.json` and pass the parsed object.

## 3. Game-loop hooks

```js
function update(deltaMs, inputEvents) {
  for (const event of inputEvents) {
    fighter.handleInput(event.action, event.timestampMs);
  }
  fighter.update(deltaMs);
}

function render(ctx, worldX, groundY) {
  fighter.draw(ctx, worldX, groundY, { scale: 1.5 });
}

// On taking damage:
fighter.receiveHit("heavy", 280); // light | heavy | launch | combo
```

`timestampMs` must use the same monotonic millisecond timebase for all input events. `deltaMs` is elapsed frame time, not an absolute timestamp.

## 4. Connect game-specific systems

- Call `handleInput()` from the game's input layer after input normalization.
- Drive `receiveHit()` from the combat/hit-confirm system, not from sprite overlap alone.
- Keep damage, hitboxes, hurtboxes, invulnerability, frame advantage, and multiplayer authority in the existing Potreby combat code.
- Use the animation IDs in `roster.json` as the content contract. Do not trigger `ultimate` without the game's resource/cooldown check.

## 5. Required art naming

Use the action IDs in `roster.json` verbatim. For each animation, pack its frames in chronological order and create one animation entry with a stable list of frame IDs. Keep all frames for a fighter at a consistent world scale and baseline. Mirror a sprite at render time for facing; do not create a second left-facing art set unless a move is asymmetric.
