import test from "node:test";
import assert from "node:assert/strict";
import { readFile } from "node:fs/promises";

const read = (path) => readFile(new URL(path, import.meta.url), "utf8");

test("desktop shell uses one canonical 2027 visual adapter", async () => {
  const html = await read("../desktop/index.html");
  assert.match(html, /href="\.\.\/design-system\/ivhs-ui-2027\.css"/);
  assert.match(html, /href="ui-2027\.css"/);
  for (const obsolete of [
    "ui-resolution-layout-v2.css",
    "mora-visual-tokens.v1.css",
    "mora-cinematic.css",
    "dak-mora-2027.css",
    "mora-2027.css",
    "ivhs-concept-2027.css",
    "mora-figma-native-v3.css",
    "uiux-premium-2027.css",
    "16x9-workspace.css",
  ]) {
    assert.equal(html.includes(obsolete), false, `unexpected stacked stylesheet: ${obsolete}`);
  }
});

test("Mora loads shared tokens and its final responsive adapter", async () => {
  const html = await read("../mora/index.html");
  assert.match(html, /href="\.\.\/design-system\/ivhs-ui-2027\.css"/);
  assert.match(html, /href="ui-2027\.css"/);
});

test("shared UI tokens define dark/light semantics and readable yellow actions", async () => {
  const css = await read("../design-system/ivhs-ui-2027.css");
  for (const token of [
    "--ivhs-page-dark",
    "--ivhs-page-light",
    "--ivhs-text-dark",
    "--ivhs-text-light",
    "--ivhs-accent: #FFE600",
    "--ivhs-on-accent: #080808",
    "prefers-reduced-motion",
    "forced-colors",
  ]) {
    assert.ok(css.includes(token), `missing shared UI token or accessibility rule: ${token}`);
  }
});

test("desktop shell is responsive through 8K logical viewports and 16:9 layouts", async () => {
  const desktop = await read("../desktop/ui-2027.css");
  const mora = await read("../mora/ui-2027.css");
  for (const [name, css] of [["desktop", desktop], ["Mora", mora]]) {
    assert.match(css, /min-width:\s*3200px/);
    assert.match(css, /min-aspect-ratio:\s*16\/9/);
    assert.match(css, /max-width:\s*600px|max-width:\s*560px/);
  }
  assert.equal(desktop.includes("zoom: var("), false);
});
