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
  const crimson = fs.readFileSync(path.join(output, "css/crimson-alert.css"), "utf8");
  assert.match(crimson, /--dak-accent: var\(--dak-critical-crimson\)/);
  assert.match(crimson, /--dak-ui-scale: 1\.15/);
  assert.match(crimson, /--dak-motion-fast: 0ms/);
  const android = fs.readFileSync(path.join(output, "android/plasma-night.xml"), "utf8");
  assert.match(android, /dak_accent/);
  console.log("DAK Shell theme token contract: PASS");
} finally { fs.rmSync(output, { recursive: true, force: true }); }