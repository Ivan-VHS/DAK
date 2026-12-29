/**
 * Input names are authored by the game (for example: lp, hp, lk, hk, forward, down).
 * Timestamps are monotonic milliseconds from the game's own clock.
 */
export class ComboRecognizer {
  constructor(combos, options = {}) {
    if (!Array.isArray(combos)) throw new TypeError("combos must be an array.");
    this.combos = combos.map((combo) => ({ ...combo, inputs: [...combo.inputs] }));
    this.maxGapMs = options.maxGapMs ?? 420;
    this.bufferMs = options.bufferMs ?? 1200;
    this.buffer = [];

    for (const combo of this.combos) {
      if (!combo.id || !Array.isArray(combo.inputs) || combo.inputs.length < 3 || combo.inputs.length > 10) {
        throw new TypeError(`Combo '${combo.id ?? "<unnamed>"}' must contain 3-10 inputs.`);
      }
    }

    this.combos.sort((a, b) => b.inputs.length - a.inputs.length);
  }

  push(input, timestampMs) {
    if (typeof input !== "string" || !input.trim()) throw new TypeError("input must be a non-empty string.");
    if (!Number.isFinite(timestampMs)) throw new TypeError("timestampMs must be finite.");

    const last = this.buffer.at(-1);
    if (last && timestampMs < last.time) {
      throw new RangeError("Input timestamps must be monotonic.");
    }

    this.buffer.push({ input, time: timestampMs });
    this.buffer = this.buffer.filter((entry) => timestampMs - entry.time <= this.bufferMs);
    return this.match(timestampMs);
  }

  match(nowMs = this.buffer.at(-1)?.time ?? 0) {
    for (const combo of this.combos) {
      const length = combo.inputs.length;
      if (this.buffer.length < length) continue;

      const suffix = this.buffer.slice(-length);
      const sequenceMatches = suffix.every((entry, index) => entry.input === combo.inputs[index]);
      if (!sequenceMatches) continue;

      const gapsAreValid = suffix.every((entry, index) => {
        if (index === 0) return nowMs - entry.time <= this.bufferMs;
        return entry.time - suffix[index - 1].time <= this.maxGapMs;
      });
      if (!gapsAreValid) continue;

      this.buffer.splice(-length, length);
      return combo;
    }
    return null;
  }

  clear() {
    this.buffer.length = 0;
  }
}
