import test from "node:test";
import assert from "node:assert/strict";
import { AnimationPlayer } from "../src/animation-player.js";
import { ComboRecognizer } from "../src/combo-recognizer.js";
import { validateAtlasManifest } from "../src/atlas.js";

const goodManifest = {
  schemaVersion: 1,
  image: "atlas.png",
  width: 256,
  height: 256,
  frames: {
    idle0: { x: 0, y: 0, w: 64, h: 96, pivotX: 0.5, pivotY: 1 },
    idle1: { x: 64, y: 0, w: 64, h: 96, pivotX: 0.5, pivotY: 1 }
  },
  characters: [{
    id: "fighter-01",
    animations: {
      idle: { frames: ["idle0", "idle1"], fps: 10, loop: true },
      punch: { frames: ["idle0", "idle1"], fps: 10, loop: false }
    }
  }]
};

test("validates an atlas manifest and catches out-of-bounds rectangles", () => {
  assert.deepEqual(validateAtlasManifest(goodManifest), []);
  const broken = structuredClone(goodManifest);
  broken.frames.idle0.x = 250;
  assert.ok(validateAtlasManifest(broken).some((message) => message.includes("exceeds atlas bounds")));
});

test("animation player advances, loops and stops on a one-shot action", () => {
  const atlas = {
    getAnimation: (_characterId, id) => goodManifest.characters[0].animations[id],
    drawFrame: () => ({ width: 64, height: 96 })
  };
  const player = new AnimationPlayer({ atlas, characterId: "fighter-01" });

  player.play("idle");
  player.update(100);
  assert.equal(player.getSnapshot().frameIndex, 1);
  player.update(100);
  assert.equal(player.getSnapshot().frameIndex, 0);

  player.play("punch");
  const completed = player.update(250);
  assert.equal(completed, true);
  assert.equal(player.getSnapshot().finished, true);
  assert.equal(player.getSnapshot().frameIndex, 1);
});

test("combo recognizer matches a 3-input suffix and enforces timing", () => {
  const recognizer = new ComboRecognizer([
    { id: "combo-test", inputs: ["lp", "lp", "hk"], animation: "combo_01" }
  ], { maxGapMs: 300, bufferMs: 900 });

  assert.equal(recognizer.push("lp", 0), null);
  assert.equal(recognizer.push("lp", 120), null);
  const matched = recognizer.push("hk", 250);
  assert.equal(matched.id, "combo-test");
  assert.equal(recognizer.buffer.length, 0);

  recognizer.push("lp", 1000);
  recognizer.push("lp", 1400);
  assert.equal(recognizer.push("hk", 1450), null);
});

test("fighter runtime blocks input during hit stun", async () => {
  const { FighterRuntime } = await import("../src/fighter-runtime.js");
  const animations = {
    idle: { frames: ["idle0"], fps: 10, loop: true },
    attack_hand_light: { frames: ["idle0"], fps: 10, loop: false },
    hit_heavy: { frames: ["idle0"], fps: 10, loop: false }
  };
  const atlas = {
    getCharacter: () => ({ id: "fighter-01" }),
    getAnimation: (_id, animationId) => animations[animationId],
    drawFrame: () => ({ width: 64, height: 96 })
  };
  const fighter = new FighterRuntime({ atlas, characterId: "fighter-01", combos: [] });
  fighter.receiveHit("heavy", 300);
  assert.equal(fighter.handleInput("lp", 100).type, "blocked");
  fighter.update(301);
  assert.equal(fighter.getSnapshot().hitStunMs, 0);
});
