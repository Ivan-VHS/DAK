import test from "node:test";
import assert from "node:assert/strict";
import { readFile } from "node:fs/promises";

const read = (path) => readFile(new URL(path, import.meta.url), "utf8");

test("MORA theme contract provides distinct Light and Dark semantic palettes", async () => {
  const theme = JSON.parse(await read("../mora/theme.json"));
  assert.equal(theme.schema, "mora.theme.v1");
  assert.ok(theme.palettes.dark && theme.palettes.light);
  for (const mode of ["dark", "light"]) {
    for (const token of ["canvas","page","surface","elevated","text","secondary","muted","brand","brandHover","onBrand","border","selection","focus","success","warning","danger","info"]) {
      assert.match(theme.palettes[mode][token], /^#[0-9a-f]{6}$/i, mode + "." + token);
    }
  }
  assert.equal(theme.interaction.minimumTargetPx, 44);
});

test("MORA shell avoids unverified device telemetry and references an existing theme selector", async () => {
  const [html, app] = await Promise.all([
    read("../ecosystem/mora/index.html"),
    read("../ecosystem/mora/app.js")
  ]);
  assert.doesNotMatch(html, /86%|>\s*Wi-Fi\s*</i);
  assert.match(html, /Локальный сеанс/);
  assert.match(app, /data-theme-mode="dark"/);
  assert.match(app, /data-theme-mode="light"/);
  assert.doesNotMatch(app, /category-shell\.js|DUCK_ACCENT/);
  assert.match(app, /const root = document\.documentElement;/);
});

test("MORA stylesheet includes responsive, focus, touch and reduced-motion contracts", async () => {
  const css = await read("../ecosystem/mora/styles.css");
  assert.match(css, /html, body\s*\{[^}]*font-size:\s*16px/s);
  assert.match(css, /\.window-close\s*\{[^}]*width:\s*44px/s);
  assert.match(css, /\.jora-factory/);
  assert.match(css, /\.jora-fieldset/);
  assert.match(css, /:focus-visible/);
  assert.match(css, /prefers-reduced-motion:\s*reduce/);
  assert.match(css, /prefers-reduced-motion/);
});

test("service worker only precaches assets wired into the shell", async () => {
  const [sw, html] = await Promise.all([
    read("../ecosystem/mora/service-worker.js"),
    read("../ecosystem/mora/index.html")
  ]);
  assert.doesNotMatch(sw, /news-feed\.css|i18n\.js|categories\.v1\.json|glass-noise\.svg/);
  assert.doesNotMatch(html, /news-feed\.css/);
  assert.match(sw, /\.\/jora\.js/);
});


test("MORA window and Jora live-region behavior supports keyboard and screen-reader users", async () => {
  const [html, app] = await Promise.all([
    read("../ecosystem/mora/index.html"),
    read("../ecosystem/mora/app.js")
  ]);
  assert.doesNotMatch(html, /id="window-layer"[^>]*aria-live/);
  assert.match(app, /data-jora-preview role="status" aria-live="polite" aria-atomic="true"/);
  assert.match(app, /function restoreWindowFocus/);
  assert.match(app, /if \(event\.key !== "Escape"\) return;/);
});


test("standalone DAK mobile shell has safe-area, accessible targets and reduced-motion support", async () => {
  const [html, css] = await Promise.all([
    read("../mobile-dak/index.html"),
    read("../mobile-dak/styles.css")
  ]);
  assert.match(html, /viewport-fit=cover/);
  assert.match(html, /name="color-scheme"/);
  assert.match(css, /--mora-mobile-target:44px/);
  assert.match(css, /env\(safe-area-inset-bottom\)/);
  assert.match(css, /:focus-visible/);
  assert.match(css, /prefers-reduced-motion:reduce/);
});


test("Future Luminous material tokens are shared without replacing product identity", async () => {
  const [tokens, desktopCss, moraCss, mobileCss, moraSw, mobileSw] = await Promise.all([
    read("../design-system/future-luminous-shell-v1.css"),
    read("../desktop/technical-atlas.css"),
    read("../ecosystem/mora/styles.css"),
    read("../mobile-dak/styles.css"),
    read("../ecosystem/mora/service-worker.js"),
    read("../mobile-dak/sw.js")
  ]);
  assert.match(tokens, /--fl-shell-shadow/);
  assert.match(tokens, /--fl-panel-wash/);
  assert.match(tokens, /prefers-reduced-transparency/);
  assert.match(tokens, /prefers-reduced-motion/);
  assert.ok(desktopCss.includes("future-luminous-shell-v1.css"));
  assert.ok(moraCss.includes("future-luminous-shell-v1.css"));
  assert.ok(mobileCss.includes("future-luminous-shell-v1.css"));
  assert.match(desktopCss, /--atlas-canvas/);
  assert.match(moraCss, /--mora-brand:\s*#FFD700/);
  assert.match(mobileCss, /--gold:#d6b16c/);
  assert.match(moraSw, /mora-shell-v13-future-luminous/);
  assert.match(moraSw, /MATERIAL_STYLESHEET/);
  assert.match(mobileSw, /mobile-dak-shell-v2-future-luminous/);
  assert.match(mobileSw, /future-luminous-shell-v1\.css/);
});
