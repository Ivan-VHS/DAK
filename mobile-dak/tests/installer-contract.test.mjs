import test from "node:test";
import assert from "node:assert/strict";
import { readFile } from "node:fs/promises";

const read = path => readFile(new URL("../" + path, import.meta.url), "utf8");

test("installer page exposes the PWA manifest and an accessible primary action", async () => {
  const html = await read("install.html");
  assert.match(html, /rel="manifest"/);
  assert.match(html, /id="installButton"/);
  assert.match(html, /aria-live="polite"/);
  assert.match(html, /blackline\.html/);
});

test("installer handles Android prompts, iOS home-screen flow and installed mode", async () => {
  const js = await read("installer.js");
  assert.match(js, /beforeinstallprompt/);
  assert.match(js, /navigator\.standalone/);
  assert.match(js, /Add to Home Screen|На экран Домой/);
  assert.match(js, /display-mode: standalone/);
  assert.match(js, /isSecureContext/);
});

test("installer palette stays black, white and yellow without glow treatments", async () => {
  const css = await read("installer.css");
  assert.match(css, /--dak-black:\s*#080808/i);
  assert.match(css, /--dak-white:\s*#F4F2EA/i);
  assert.match(css, /--dak-yellow:\s*#FFD400/i);
  assert.doesNotMatch(css, /text-shadow\s*:/i);
  assert.doesNotMatch(css, /drop-shadow\s*\(/i);
  assert.match(css, /prefers-reduced-motion/);
});

test("service worker caches the installer files for repeat visits", async () => {
  const sw = await read("sw.js");
  assert.match(sw, /dak-anthem-shell-v5/);
  assert.match(sw, /\.\/install\.html/);
  assert.match(sw, /\.\/installer\.css/);
  assert.match(sw, /\.\/installer\.js/);
});
