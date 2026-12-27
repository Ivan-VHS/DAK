import { AnimationPlayer } from "./animation-player.js";
import { ComboRecognizer } from "./combo-recognizer.js";
import { PotrebyStateError } from "./errors.js";

const INPUT_TO_ANIMATION = Object.freeze({
  lp: "attack_hand_light",
  mp: "attack_hand_medium",
  hp: "attack_hand_heavy",
  lk: "attack_leg_light",
  mk: "attack_leg_medium",
  hk: "attack_leg_heavy",
  guard: "defense_high",
  jump: "jump_start",
  forward: "move_forward",
  back: "move_back",
  dash: "dash_forward",
  backdash: "backdash",
  low_guard: "defense_low",
  parry: "parry",
  special: "ultimate",
  ultimate: "ultimate"
});

export class FighterRuntime {
  constructor({ atlas, characterId, combos = [], onAnimationComplete = null }) {
    this.character = atlas.getCharacter(characterId);
    this.player = new AnimationPlayer({
      atlas,
      characterId,
      onComplete: onAnimationComplete
    });
    this.comboRecognizer = new ComboRecognizer(combos);
    this.characterId = characterId;
    this.state = "idle";
    this.facing = 1;
    this.hitStunMs = 0;
    this.player.play("idle");
  }

  setFacing(direction) {
    if (direction !== -1 && direction !== 1) {
      throw new RangeError("direction must be -1 (left) or 1 (right).");
    }
    this.facing = direction;
  }

  handleInput(input, timestampMs) {
    if (this.hitStunMs > 0) {
      return { type: "blocked", reason: "hitstun", remainingMs: this.hitStunMs };
    }

    const combo = this.comboRecognizer.push(input, timestampMs);
    if (combo) {
      this.play(combo.animation ?? "combo_01", { force: true });
      return { type: "combo", combo };
    }

    const animationId = INPUT_TO_ANIMATION[input];
    if (!animationId) return { type: "buffered", input };
    this.play(animationId, { force: true });
    return { type: "action", animationId };
  }

  play(animationId, options = {}) {
    if (this.hitStunMs > 0 && !options.force && !animationId.startsWith("hit_")) {
      return false;
    }
    this.player.play(animationId, { restart: options.restart ?? true });
    this.state = animationId;
    return true;
  }

  receiveHit(kind = "light", stunMs = 220) {
    const reactions = {
      light: "hit_light",
      heavy: "hit_heavy",
      launch: "hit_launch",
      combo: "hit_combo"
    };
    const animationId = reactions[kind];
    if (!animationId) throw new PotrebyStateError(`Unsupported hit reaction '${kind}'.`, { kind });
    this.hitStunMs = Math.max(0, Number(stunMs) || 0);
    this.play(animationId, { force: true });
  }

  update(deltaMs) {
    if (!Number.isFinite(deltaMs) || deltaMs < 0) throw new RangeError("deltaMs must be non-negative.");
    this.hitStunMs = Math.max(0, this.hitStunMs - deltaMs);
    const completed = this.player.update(deltaMs);
    if (completed && this.hitStunMs === 0) {
      this.play("idle", { force: true });
    }
    return completed;
  }

  draw(ctx, x, y, options = {}) {
    return this.player.draw(ctx, x, y, {
      ...options,
      flipX: this.facing < 0
    });
  }

  getSnapshot() {
    return {
      characterId: this.characterId,
      state: this.state,
      facing: this.facing,
      hitStunMs: this.hitStunMs,
      animation: this.player.getSnapshot()
    };
  }
}
