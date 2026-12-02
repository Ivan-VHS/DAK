import test from "node:test";
import assert from "node:assert/strict";
import { readFile } from "node:fs/promises";

const html = await readFile(new URL("../mora/index.html", import.meta.url), "utf8");
const css = await readFile(new URL("../mora/styles.css", import.meta.url), "utf8");
const js = await readFile(new URL("../mora/app.js", import.meta.url), "utf8");
const registry = JSON.parse(await readFile(new URL("../mora/apps.json", import.meta.url), "utf8"));
const policy = JSON.parse(await readFile(new URL("../mora/system-policy.json", import.meta.url), "utf8"));

const coreAppIds = ["cockos", "kavun", "kabon", "gloverty", "po", "news", "illidia", "unify"];
const extensionAppIds = [
  "sestem", "setupup", "orriganize", "abriganza", "olaab", "concrete-thump",
  "seu-beu", "love-il", "poi", "poi-2", "po-2", "gamecharager", "exedotexe", "red-sparrow"
];
const systemAppIds = [
  "mora-ai", "security", "updates", "runtime", "workspace", "provenance", "mora-boost", "desktop", "mora-commons", "jora"
];
const appIds = [...coreAppIds, ...extensionAppIds, ...systemAppIds];

test("desktop exposes 21 first-party apps and nine system tools", () => {
  for (const id of appIds) {
    const matches = html.match(new RegExp('data-app="' + id + '"', "g")) || [];
    assert.ok(matches.length >= 1, id + " is missing from the desktop");
    const appKey = id.includes("-") ? '"' + id + '"' : id;
    assert.ok(js.includes(appKey + ": { name:"), id + " must have an app definition");
  }
  for (const id of coreAppIds) {
    const matches = html.match(new RegExp('data-app="' + id + '"', "g")) || [];
    assert.ok(matches.length >= 2, id + " must remain available from desktop and dock/widget");
  }
  assert.deepEqual(registry.built_in_apps.map((app) => app.id), appIds);
  assert.equal(registry.system_services.length, 14);
  assert.ok(html.includes('id="extension-app-grid"'));
  for (const id of extensionAppIds) {
    assert.ok(html.includes('data-app="' + id + '"'), id + " is missing from the extension grid");
    assert.ok(js.includes('case "' + id + '"'), id + " is missing an extension panel");
    assert.ok(registry.built_in_apps.some((app) => app.id === id), id + " is missing from the registry");
  }
  for (const name of ["Sestem", "SetupUP", "ORGze", "Abriganza", "Olaab",
    "Concrete Thump", "Seu-Beu", "Love-IL", "Poi", "Poi-2", "Po-2", "GameCharager", "EXEdotEXE"]) {
    assert.ok(html.includes(name) || js.includes(name), name + " label is missing");
  }
});

test("newspaper is a first-party app with a scoped paper surface and GDELT data module", () => {
  assert.ok(html.includes('data-app="news"'));
  assert.ok(html.includes("Газета"));
  assert.ok(js.includes('case "news":'));
  assert.ok(js.includes("initializeNewsPanel"));
  assert.ok(js.includes('from "./news.js"'));
  assert.ok(css.includes('.app-window[data-window="news"]'));
  assert.ok(css.includes(".newspaper-masthead"));
  assert.ok(css.includes(".newspaper-story-lead"));
});

test("required dashboard surfaces and launch affordances are present", () => {
  for (const id of ["hero-clock", "hero-date", "active-app", "app-grid", "system-app-grid", "window-layer", "toast"]) {
    assert.ok(html.includes('id="' + id + '"'), id + " is missing");
  }
  assert.ok(html.includes('aria-label="Панель приложений"'));
  assert.ok(html.includes('data-app="workspace"'));
  assert.ok(html.includes('data-app="foundry"'));
  assert.ok(html.includes("30 ПРИЛОЖЕНИЙ И ИНСТРУМЕНТОВ"));
  assert.ok(js.includes('case "foundry":'));
  assert.ok(js.includes("duckos foundry gui"));
  assert.ok(js.includes("duckos foundry plan --profile preventive"));
  assert.ok(html.includes("status-control"));
  assert.ok(html.includes('data-app="desktop"'));
  assert.ok(js.includes('case "desktop":'));
  assert.equal(policy.capabilities.desktop_optimizer.maturity, "partial");
  assert.equal(policy.capabilities.foundry_operations.maturity, "partial");
});

test("system panels expose approvals, permissions, recovery and local file inspection", () => {
  for (const marker of [
    "data-intent-form", "data-intent-preview", "approve-intent", "deny-intent",
    "data-capability", "save-recovery", "restore-recovery", "preview-update",
    "data-executable-file", "data-provenance-file", "data-power-profile",
    "data-setting", "data-extension-form", "data-archive-file", "data-beat-range",
    "Единая палитра DuckOS", "data-share-check"
  ]) {
    assert.ok(js.includes(marker), "missing system control: " + marker);
  }
  assert.ok(js.includes('event.key.toLowerCase() === "k"'));
  assert.ok(js.includes("Ctrl+K") === false);
});

test("newspaper print colors stay inside the news window", () => {
  const newspaperColors = [
    "#E5D7B7", "#F2E8D4", "#2C261D", "#6C5B43",
    "#A8997C", "#7E3428", "#FAF7EF", "#584C3A"
  ];
  for (const color of newspaperColors) {
    const matches = [...css.matchAll(new RegExp(color, "gi"))];
    assert.ok(matches.length > 0, color + " is missing from the newspaper surface");
    for (const match of matches) {
      const preceding = css.slice(0, match.index);
      const selector = preceding.slice(preceding.lastIndexOf("}") + 1, preceding.lastIndexOf("{")).trim();
      assert.ok(
        selector.includes("newspaper") || selector.includes('[data-window="news"]'),
        color + " escaped the scoped newspaper surface in " + selector
      );
    }
  }
});

test("shell policy keeps prototype and native-service maturity separate", () => {
  assert.equal(policy.desktop, "Mora");
  assert.equal(policy.product, "DuckOS");
  assert.equal(policy.capabilities.local_ai_and_npu.maturity, "planned");
  assert.equal(policy.capabilities.immutable_updates.maturity, "planned");
  assert.equal(policy.capabilities.compatibility.maturity, "partial");
  assert.ok(policy.capabilities.zero_trust_permissions.scope.includes("no kernel enforcement"));
});

test("the desktop remains self-contained and responsive", () => {
  assert.ok(!/<script[^>]+src=["']https?:/i.test(html));
  assert.ok(!/<link[^>]+href=["']https?:/i.test(html));
  assert.ok(css.includes("@media (max-width:760px)"));
  assert.ok(css.includes("backdrop-filter"));
  assert.ok(css.includes("prefers-reduced-motion"));
  assert.ok(css.includes(".reduce-motion"));
});


const theme = JSON.parse(await readFile(new URL("../mora/theme.json", import.meta.url), "utf8"));
const manifest = JSON.parse(await readFile(new URL("../mora/manifest.webmanifest", import.meta.url), "utf8"));
const serviceWorker = await readFile(new URL("../mora/service-worker.js", import.meta.url), "utf8");
const icon = await readFile(new URL("../mora/icon.svg", import.meta.url), "utf8");

function relativeLuminance(hex) {
  const channels = hex.match(/[0-9a-f]{2}/gi).map((part) => parseInt(part, 16) / 255);
  const linear = channels.map((value) =>
    value <= 0.04045 ? value / 12.92 : ((value + 0.055) / 1.055) ** 2.4
  );
  return 0.2126 * linear[0] + 0.7152 * linear[1] + 0.0722 * linear[2];
}

function contrastRatio(foreground, background) {
  const values = [relativeLuminance(foreground), relativeLuminance(background)].sort((a, b) => b - a);
  return (values[0] + 0.05) / (values[1] + 0.05);
}

test("Mora uses one accessible black, white and yellow DuckOS palette", () => {
  assert.equal(theme.schema, "mora.theme.v1");
  assert.equal(theme.defaultPalette, "duck");
  assert.deepEqual(Object.keys(theme.palettes), ["duck"]);
  const palette = theme.palettes.duck;
  assert.equal(palette.page, "#050505");
  assert.equal(palette.surface, "#101010");
  assert.equal(palette.elevated, "#181818");
  assert.equal(palette.secondary, "#E5E5E5");
  assert.equal(palette.muted, "#A6A6A6");
  assert.equal(palette.text, "#FFFFFF");
  assert.equal(palette.brand, "#FFD700");
  assert.equal(palette.danger, "#C43A45");
  assert.ok(contrastRatio(palette.text, palette.page) >= 7);
  assert.ok(contrastRatio(palette.text, palette.surface) >= 7);
  assert.ok(contrastRatio(palette.muted, palette.page) >= 4.5);
  assert.ok(contrastRatio(palette.onBrand, palette.brand) >= 4.5);
  assert.ok(contrastRatio(palette.onDanger, palette.danger) >= 4.5);
  for (const key of ["statusSuccess", "statusWarning", "statusError", "statusInfo"]) {
    assert.ok(contrastRatio(palette[key], palette.page) >= 4.5, key + " must remain legible");
  }
  assert.ok(contrastRatio(palette.onSecondaryAccent, palette.secondaryAccent) >= 4.5);
  assert.equal(manifest.name, "Mora — DuckOS Desktop");
  assert.equal(manifest.theme_color, "#070707");
  assert.equal(manifest.background_color, "#050505");
  assert.ok(html.includes('name="theme-color" content="#070707"'));
  assert.ok(html.includes('id="mora-folds"'));
  assert.ok(html.includes('id="mora-fold-pattern"'));
  assert.ok(html.includes('Единая палитра DuckOS'));
  assert.ok(html.includes('data-app="mora-commons"'));
  assert.ok(css.includes(':root[data-theme="duck"]'));
  assert.ok(!/data-theme="(amber|dark|light)"/.test(css));
  assert.ok(css.includes("#FFD700"));
  assert.ok(css.includes(".commons-grid"));
  const allowedColors = new Set([
    "#050505", "#070707", "#080808", "#101010", "#151515", "#181818", "#242424", "#3A3A3A", "#3A3100",
    "#A6A6A6", "#C43A45", "#E5E5E5", "#FFFFFF", "#FFD700", "#FFE45C"
  ].map((color) => color.toLowerCase()));
  const cssColors = [...css.matchAll(/#[0-9a-f]{6}/gi)].map((match) => match[0].toLowerCase());
  assert.ok(cssColors.every((color) => allowedColors.has(color)), "CSS uses only Duck palette colors");
  const inlineColors = [...html.matchAll(/#[0-9a-f]{6}/gi)].map((match) => match[0].toLowerCase());
  assert.ok(inlineColors.every((color) => allowedColors.has(color)), "HTML and SVG use only Duck palette colors");
  assert.ok(js.includes('document.documentElement.dataset.theme = "duck"'));
  assert.ok(js.includes('const DUCK_ACCENT = "#FFD700";'));
  assert.ok(icon.includes('stop-color="#ffd700"'));
  assert.ok(icon.includes('fill="#070707"'));
  assert.ok(!js.includes("nextTheme"));
  assert.ok(!js.includes("data-setup-theme"));
  assert.ok(!html.includes('data-action="toggle-theme"'));
  assert.ok(serviceWorker.includes("mora-shell-v10-imperial-noir-glass"));
  assert.ok(serviceWorker.includes("./local-store.js"));
  assert.ok(serviceWorker.includes("./commons-catalog.js"));
  assert.ok(serviceWorker.includes("./core.js"));
  assert.ok(serviceWorker.includes("self.location.origin"));
});


test("glass materials use bounded progressive enhancement and accessible fallbacks", () => {
  const glass = theme.materials?.glass;
  assert.equal(theme.version, 4);
  assert.ok(glass, "glass material contract must be present");
  assert.equal(glass.progressiveEnhancement, true);
  assert.equal(glass.fallback, "#151515");
  assert.equal(glass.strongFallback, "#080808");
  assert.equal(glass.blurPx, 18);
  assert.equal(glass.strongBlurPx, 22);
  assert.equal(glass.mobileBlurPx, 10);
  assert.equal(glass.maxConcurrentBlurLayers, 5);
  assert.deepEqual(glass.blurSurfaces, ["statusbar", "widget-card", "dock", "app-window", "toast"]);
  assert.deepEqual(glass.performance, {
    maxConcurrentBlurLayers: 5,
    mobileBlurReductionPercent: 44,
    opaqueFallbackRequired: true,
    animateBackdropFilter: false
  });
  assert.equal(glass.blurSurfaces.length, glass.maxConcurrentBlurLayers);
  for (const surface of glass.blurSurfaces) {
    assert.ok(css.includes("." + surface), "missing glass surface selector: " + surface);
  }
  assert.equal(glass.reducedTransparency, "opaque");
  assert.equal(glass.forcedColors, "system");
  assert.deepEqual(glass.nativeBackdrops.windows, {
    api: "DwmSetWindowAttribute",
    attribute: 38,
    mainWindowType: 2,
    requiresSystemBackdropSupport: true,
    fallback: "opaque"
  });
  assert.equal(glass.nativeBackdrops.otherPlatforms, "opaque");
  assert.ok(css.includes("@supports ((backdrop-filter: blur(1px))"));
  assert.ok(css.includes("@media (prefers-reduced-transparency: reduce)"));
  assert.ok(css.includes(":root.reduce-transparency"));
  assert.ok(js.includes('classList.toggle("reduce-transparency", preferences.appearance.reduceTransparency)'));
  assert.ok(js.includes('data-setting="reduceTransparency"'));
  assert.ok(css.includes("@media (forced-colors: active)"));
  assert.ok(css.includes("backdrop-filter: none"));
  assert.ok(css.includes("--mora-glass-fallback"));
});


test("Mora exposes ergonomic density, focus, target sizing and keyboard alternatives", () => {
  assert.ok(html.includes('class="skip-link" href="#app-grid"'));
  assert.ok(html.includes('aria-label="Системная панель"'));
  assert.ok(css.includes(":focus-visible"));
  assert.ok(css.includes("outline: 3px solid"));
  assert.ok(css.includes(':root[data-density="compact"]'));
  assert.ok(css.includes(".window-close"));
  assert.ok(css.includes("min-height: 44px"));
  assert.ok(css.includes(".statusbar .status-control { min-height: 44px; }"));
  assert.ok(js.includes('data-density="comfortable"'));
  assert.ok(js.includes('data-density="compact"'));
  assert.ok(js.includes('dataset.density = preferences.appearance.density'));
  assert.ok(js.includes('tabindex="0" aria-label="Панель окна.'));
  assert.ok(js.includes("windowLayer.addEventListener(\"keydown\""));
  assert.ok(js.includes("returnFocus.focus()"));
  assert.ok(js.includes('event.key === ","'));
});
