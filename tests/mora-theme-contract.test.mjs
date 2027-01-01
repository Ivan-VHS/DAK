import test from "node:test";
import assert from "node:assert/strict";
import { readFileSync } from "node:fs";

const read = (path) => readFileSync(new URL(path, import.meta.url), "utf8");
const theme = JSON.parse(read("../mora/theme.json"));
const validator = read("../tools/validate_mora_visual_system.py");
const nativeLoader = read("../desktop-native/src/mora_theme.hpp");
const engineering = read("../MORA_DESIGN_SYSTEM.md");

function luminance(value) {
  assert.match(value, /^#[0-9A-Fa-f]{6}$/);
  const channels = [1, 3, 5].map((offset) => parseInt(value.slice(offset, offset + 2), 16) / 255);
  const linear = channels.map((channel) => channel <= 0.04045
    ? channel / 12.92
    : ((channel + 0.055) / 1.055) ** 2.4);
  return 0.2126 * linear[0] + 0.7152 * linear[1] + 0.0722 * linear[2];
}

function contrast(first, second) {
  const [lighter, darker] = [luminance(first), luminance(second)].sort((a, b) => b - a);
  return (lighter + 0.05) / (darker + 0.05);
}

test("Mora exposes exactly one fixed DAK appearance", () => {
  assert.equal(theme.schema, "mora.theme.v1");
  assert.equal(theme.version, 7);
  assert.deepEqual(Object.keys(theme.palettes), ["DAK"]);
  assert.equal(theme.defaultPalette, "DAK");
  assert.equal(theme.palettes.DAK.page, "#080A0C");
  assert.equal(theme.palettes.DAK.surface, "#11161A");
  assert.equal(theme.palettes.DAK.elevated, "#1B2226");
  assert.equal(theme.palettes.DAK.text, "#F4F6F3");
  assert.equal(theme.palettes.DAK.accent, "#FFD84D");
  assert.equal(theme.palettes.DAK.brand, "#FFD84D");
});

test("Mora semantic text and focus pairs meet their documented contrast thresholds", () => {
  const palette = theme.palettes.DAK;
  for (const [foreground, background] of [
    ["text", "page"],
    ["secondary", "surface"],
    ["muted", "surface"],
    ["onAccent", "accent"],
    ["onBrand", "brand"],
  ]) {
    assert.ok(contrast(palette[foreground], palette[background]) >= 4.5,
      `${foreground}/${background} must meet 4.5:1`);
  }
  assert.ok(contrast(palette.focus, palette.page) >= 3.0, "focus must meet 3:1");
});

test("Mora geometry keeps 4px rhythm and at least 44px interactive targets", () => {
  assert.deepEqual(theme.spacing, [4, 8, 12, 16, 24, 32, 48]);
  assert.equal(theme.interaction.minimumTargetPx, 44);
  assert.equal(theme.interaction.focusRingPx, 2);
  assert.equal(theme.motion.reduceMotionMaxMs, 0);
  assert.equal(theme.motion.ecoVisualsMaxMs, 0);
});

test("native Qt theme loader remains connected to the one DAK palette", () => {
  assert.match(nativeLoader, /mora\/theme\.json/);
  assert.match(nativeLoader, /defaultPalette/);
  assert.match(validator, /set\(palettes\) == \{"DAK"\}/);
  assert.match(validator, /contrast\(palette\[foreground\], palette\[background\]\)/);
});

test("Mora's normative design contract explicitly rejects user-selectable palette cycling", () => {
  assert.match(engineering, /exactly one palette, `DAK`/i);
  assert.match(engineering, /no theme-cycling control/i);
});
