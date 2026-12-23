import test from "node:test";
import assert from "node:assert/strict";
import { readFile } from "node:fs/promises";

const read = path => readFile(new URL("../" + path, import.meta.url), "utf8");

test("iPhone shell has Apple web-app metadata and manifest", async () => {
  const html = await read("blackline.html");
  assert.match(html, /rel="manifest"/);
  assert.match(html, /apple-mobile-web-app-capable/);
  assert.match(html, /apple-mobile-web-app-title/);
  assert.match(html, /apple-touch-icon/);
});

test("install page explains Safari Add to Home Screen without pretending to install an IPA", async () => {
  const html = await read("install.html");
  assert.match(html, /На экран Домой/);
  assert.match(html, /Открыть как веб-приложение/);
  assert.match(html, /не прошивка и не замена iOS/);
  assert.match(html, /blackline\.html/);
});

test("install script detects iOS Safari and installed standalone mode", async () => {
  const js = await read("install.js");
  assert.match(js, /navigator\.standalone/);
  assert.match(js, /display-mode: standalone/);
  assert.match(js, /iPhone\|iPad\|iPod/);
  assert.match(js, /navigator\.serviceWorker\.register/);
});

test("offline cache includes the iPhone install entry point and icon", async () => {
  const sw = await read("sw.js");
  assert.match(sw, /install\.html/);
  assert.match(sw, /install\.js/);
  assert.match(sw, /apple-touch-icon\.png/);
});

test("iOS adapter declares an installable PWA, not a native OS port", async () => {
  const adapter = JSON.parse(await read("adapter.v1.json"));
  assert.equal(adapter.platforms.ios.status, "pwa-installable");
  assert.match(adapter.platforms.ios.delivery, /Safari Add to Home Screen/);
  assert.match(adapter.platforms.ios.delivery, /no iOS entitlements/);
});
