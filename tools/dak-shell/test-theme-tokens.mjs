import assert from "node:assert/strict";
import fs from "node:fs";
import os from "node:os";
import path from "node:path";
import { fileURLToPath } from "node:url";
import { compileThemeTokens } from "./build-theme-tokens.mjs";

const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), "../..");
const tokens = JSON.parse(fs.readFileSync(path.join(root, "design-system/dak-shell.tokens.v1.json"), "utf8"));
const output = fs.mkdtempSync(path.join(os.tmpdir(), "dak-shell-token-test-"));
try {
  const generated = compileThemeTokens(tokens, output);
  assert.equal(generated.length, 12, "three themes must compile into four platform formats");
  for (const relative of generated) assert.ok(fs.statSync(path.join(output, relative)).size > 100, relative + " must not be empty");
  for (const relative of generated.filter((entry) => entry.startsWith("android/"))) {
    const slug = path.basename(relative, ".xml").replaceAll("-", "_");
    const committed = path.join(root, "src/desktop-native/android-launcher/app/src/main/res/values", "dak_" + slug + ".xml");
    assert.equal(fs.readFileSync(committed, "utf8"), fs.readFileSync(path.join(output, relative), "utf8"), "Android resource must match the JSON source: " + slug);
  }
  const crimson = fs.readFileSync(path.join(output, "css/crimson-alert.css"), "utf8");
  assert.match(crimson, /--dak-accent: var\(--dak-critical-crimson\)/);
  assert.match(crimson, /--dak-ui-scale: 1\.15/);
  assert.match(crimson, /--dak-motion-fast: 0ms/);
  assert.match(crimson, /--dak-shadow-low:/);
  assert.match(crimson, /--dak-font-display-min: 32px/);
  const android = fs.readFileSync(path.join(output, "android/plasma-night.xml"), "utf8");
  assert.match(android, /dak_plasma_night_accent/);
  assert.match(android, /dak_plasma_night_display_font_min/);
  assert.match(android, /dak_plasma_night_space_1/);
  assert.match(android, /dak_plasma_night_shadow_low/);
  console.log("DAK Shell theme token contract: PASS");
} finally { fs.rmSync(output, { recursive: true, force: true }); }