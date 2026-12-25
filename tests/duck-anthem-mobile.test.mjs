import assert from "node:assert/strict";
import { readFile } from "node:fs/promises";
import { dirname, resolve } from "node:path";
import { fileURLToPath } from "node:url";
import test from "node:test";

const root = resolve(dirname(fileURLToPath(import.meta.url)), "..");
const read = path => readFile(resolve(root, path), "utf8");

test("Duck Anthem PWA contains the concept screens and navigation", async () => {
  const html = await read("mobile-dak/index.html");
  for (const id of ["lock", "home", "apps", "settings", "about", "panel"]) {
    assert.match(html, new RegExp('id="' + id + '"'), "missing " + id + " screen");
  }
  assert.match(html, /id="unlock-button"/);
  assert.match(html, /id="home-apps"/);
  assert.match(html, /id="library"/);
  assert.match(html, /anthem-theme\\.css/);
});

test("Duck Anthem visual system stays black, white and yellow", async () => {
  const css = await read("mobile-dak/anthem-theme.css");
  assert.match(css, /--anthem-bg:#050505/);
  assert.match(css, /--anthem-yellow:#ffd400/);
  assert.match(css, /\\.lock-screen:before/);
  assert.match(css, /\\.app-grid/);
  assert.match(css, /\\.bottom-nav/);
});

test("PWA entry, icon and offline cache point at the new shell", async () => {
  const manifest = JSON.parse(await read("mobile-dak/manifest.webmanifest"));
  const serviceWorker = await read("mobile-dak/sw.js");
  assert.equal(manifest.start_url, "./index.html");
  assert.equal(manifest.theme_color, "#050505");
  assert.equal(manifest.icons[0].src, "./assets/anthem-mark.svg");
  assert.match(serviceWorker, /anthem-theme\\.css/);
  assert.match(serviceWorker, /anthem-mark\\.svg/);
  assert.match(serviceWorker, /duck-anthem-shell-v6/);
});

test("PWA labels unavailable hardware instead of inventing kernel state", async () => {
  const html = await read("mobile-dak/index.html");
  const app = await read("mobile-dak/app.js");
  assert.match(html, /Kernel session/);
  assert.match(html, /Модель не предоставляется PWA/);
  assert.match(app, /погодный сервис не подключён/i);
  assert.match(app, /native host не подключён/i);
  assert.match(app, /navigator\\.getBattery/);
});

test("native companion uses Duck yellow without multiplying system font scale", async () => {
  const kotlin = await read("mobile-dak/android/app/src/main/java/org/ivanvhs/dakanthem/MainActivity.kt");
  assert.match(kotlin, /Color\\(0xFFFFD400\\)/);
  assert.match(kotlin, /DUCK ANTHEM/);
  assert.match(kotlin, /LocalDensity provides systemDensity/);
  assert.doesNotMatch(kotlin, /fontScale\\s*\\*\\s*2f/);
});
