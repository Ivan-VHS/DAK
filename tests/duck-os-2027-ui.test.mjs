import test from "node:test";
import assert from "node:assert/strict";
import { readFile } from "node:fs/promises";

const root = new URL("../", import.meta.url);
const read = (path) => readFile(new URL(path, root), "utf8");

test("Mora browser shell is branded Duck OS without changing internal app identifiers", async () => {
  const html = await read("desktop/index.html");
  assert.match(html, /<title>Duck OS · Mora Desktop<\/title>/);
  assert.match(html, /aria-label="Duck OS home"/);
  assert.match(html, /<span class="brand-mark" aria-hidden="true">D<\/span>/);
  assert.doesNotMatch(html, /<svg[^>]*Duck OS mark/);
  assert.match(html, /<span>Duck OS<\/span>/);
  assert.match(html, /data-app="Kaskad"/);
  assert.match(html, /data-app="Reaper"/);
});

test("Duck OS 2027 theme is the final visual layer and uses the portfolio triad", async () => {
  const html = await read("desktop/index.html");
  const css = await read("desktop/duck-os-2027.css");
  assert.match(html, /href="duck-os-2027\.css"/);
  assert.ok(html.indexOf("duck-os-2027.css") > html.indexOf("16x9-workspace.css"));
  assert.match(css, /--duck-page:\s*#050505/i);
  assert.match(css, /--duck-paper:\s*#FCFBF7/i);
  assert.match(css, /--duck-yellow:\s*#FFE600/i);
});

test("Duck OS controls keep keyboard focus, touch targets and reduced-motion support", async () => {
  const css = await read("desktop/duck-os-2027.css");
  assert.match(css, /:focus-visible/);
  assert.match(css, /min-height:\s*44px/);
  assert.match(css, /prefers-reduced-motion:\s*reduce/);
  assert.match(css, /data-theme="light"/);
  assert.doesNotMatch(css, /filter:\s*blur\(/i);
});

test("Duck OS presentation layer adds no remote font dependency", async () => {
  const css = await read("desktop/duck-os-2027.css");
  const base = await read("desktop/styles.css");
  for (const source of [css, base]) assert.doesNotMatch(source, /@import\s+url\(['"]?https?:\/\//i);
});
