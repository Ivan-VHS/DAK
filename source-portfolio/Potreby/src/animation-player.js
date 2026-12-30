import { PotrebyAssetError } from "./errors.js";

export class AnimationPlayer {
  constructor({ atlas, characterId, onComplete = null }) {
    if (!atlas) throw new TypeError("atlas is required.");
    this.atlas = atlas;
    this.characterId = characterId;
    this.onComplete = onComplete;
    this.animationId = null;
    this.animation = null;
    this.frameIndex = 0;
    this.elapsedMs = 0;
    this.finished = true;
    this.playbackRate = 1;
  }

  play(animationId, options = {}) {
    const next = this.atlas.getAnimation(this.characterId, animationId);
    const shouldRestart = options.restart !== false || this.animationId !== animationId;

    this.animationId = animationId;
    this.animation = next;
    this.playbackRate = options.playbackRate ?? 1;
    if (!Number.isFinite(this.playbackRate) || this.playbackRate <= 0) {
      throw new RangeError("playbackRate must be a positive finite number.");
    }

    if (shouldRestart) {
      this.frameIndex = 0;
      this.elapsedMs = 0;
      this.finished = false;
    }

    return this;
  }

  update(deltaMs) {
    if (!Number.isFinite(deltaMs) || deltaMs < 0) {
      throw new RangeError("deltaMs must be a non-negative finite number.");
    }
    if (!this.animation || this.finished) return false;

    this.elapsedMs += deltaMs * this.playbackRate;
    const baseFrameDuration = 1000 / this.animation.fps;
    let completedNow = false;

    while (this.elapsedMs >= baseFrameDuration && !this.finished) {
      this.elapsedMs -= baseFrameDuration;
      this.frameIndex += 1;

      if (this.frameIndex >= this.animation.frames.length) {
        if (this.animation.loop) {
          this.frameIndex = 0;
        } else {
          this.frameIndex = this.animation.frames.length - 1;
          this.finished = true;
          completedNow = true;
        }
      }
    }

    if (completedNow && typeof this.onComplete === "function") {
      this.onComplete({ characterId: this.characterId, animationId: this.animationId });
    }

    return completedNow;
  }

  draw(ctx, x, y, options = {}) {
    if (!this.animation) {
      throw new PotrebyAssetError("No animation is active.", { characterId: this.characterId });
    }
    const frameId = this.animation.frames[this.frameIndex];
    return this.atlas.drawFrame(ctx, frameId, x, y, options);
  }

  getSnapshot() {
    return {
      characterId: this.characterId,
      animationId: this.animationId,
      frameIndex: this.frameIndex,
      frameCount: this.animation?.frames.length ?? 0,
      finished: this.finished,
      loop: this.animation?.loop ?? false
    };
  }
}
