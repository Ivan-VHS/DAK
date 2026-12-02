import test from "node:test";
import assert from "node:assert/strict";
import { readFile } from "node:fs/promises";

const html = await readFile(new URL("../mora/index.html", import.meta.url), "utf8");
const css = await readFile(new URL("../mora/styles.css", import.meta.url), "utf8");
const js = await readFile(new URL("../mora/app.js", import.meta.url), "utf8");
const jora = await readFile(new URL("../mora/jora.js", import.meta.url), "utf8");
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
const nativeShellAppIds = [
  "ai-copilot", "spatial-tiler", "terminal", "clipboard-vault", "audio-matrix",
  "games-hub", "game-hud", "gamepad-profiles", "quick-macros", "notifications"
];
const appIds = [...coreAppIds, ...extensionAppIds, ...systemAppIds];

test("desktop exposes 29 applications and nine system tools through the app registry", () => {
  for (const id of appIds) {
    const matches = html.match(new RegExp('data-app="' + id + '"', "g")) || [];
    const appKey = id.includes("-") ? '"' + id + '"' : id;
    assert.ok(js.includes(appKey + ": { name:"), id + " must have an app definition");
    assert.ok(matches.length >= 1 || js.includes("card.dataset.app = appId"), id + " must be reachable from the desktop launcher");
  }
  for (const id of coreAppIds) {
    assert.ok(html.includes('data-app="' + id + '"'), id + " must remain available from the dock");
  }
  assert.deepEqual(registry.built_in_apps.map((app) => app.id), appIds);
  assert.equal(registry.system_services.length, 13);
  assert.ok(html.includes('id="blade-launcher"'));
  assert.ok(html.includes('id="blade-strip"'));
  assert.ok(html.includes('id="blade-details"'));
  assert.ok(js.includes("const BLADE_CHANNELS ="));
  for (const id of extensionAppIds) {
    assert.ok(js.includes('"' + id + '"'), id + " is missing from the launcher or panel registry");
    assert.ok(js.includes('case "' + id + '"'), id + " is missing an extension panel");
    assert.ok(registry.built_in_apps.some((app) => app.id === id), id + " is missing from the registry");
  }
  for (const name of ["Sestem", "SetupUP", "ORGze", "Abriganza", "Olaab",
    "Concrete Thump", "Seu-Beu", "Love-IL", "Poi", "Poi-2", "Po-2", "GameCharager", "EXEdotEXE"]) {
    assert.ok(html.includes(name) || js.includes(name), name + " label is missing");
  }
});

test("host-native shell panels are registered separately from the browser prototype", () => {
  assert.deepEqual(registry.native_shell_apps.map((app) => app.id), nativeShellAppIds);
  for (const app of registry.native_shell_apps) {
    assert.equal(app.maturity, "implemented_native_backend_v1", app.id + " must declare its native backend maturity");
    assert.ok(app.panel.includes(app.id), app.id + " must retain a stable panel identifier");
  }
});

test("required dashboard surfaces and launch affordances are present", () => {
  for (const id of ["hero-clock", "hero-date", "active-app", "blade-launcher", "blade-strip", "blade-counter", "blade-status", "window-layer", "toast"]) {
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
  assert.ok(js.includes('"desktop": { name:'));
  assert.ok(js.includes('case "desktop":'));
  assert.equal(policy.capabilities.desktop_optimizer.maturity, "partial");
  assert.equal(policy.capabilities.foundry_operations.maturity, "partial");
});



test("Mora layout scales across 8K, 5K, 4K, standard desktop, tablets and phones", () => {
  for (const marker of [
    "@media (min-width:1151px)",
    "@media (min-width:1920px)",
    "@media (min-width:2560px)",
    "@media (min-width:3840px)",
    "@media (min-width:5120px)",
    "@media (max-width:1150px)",
    "@media (max-width:760px)",
    "@media (max-width:480px)",
    "@media (max-width:360px)",
    "and (max-height:900px)",
    "max-aspect-ratio:16/10",
    "env(safe-area-inset-bottom)",
    "100svh",
    "100dvh"
  ]) {
    assert.ok(css.includes(marker), "missing responsive rule: " + marker);
  }
  assert.ok(html.includes("viewport-fit=cover"));
  assert.ok(css.includes("width:min(82vw,4200px)"));
  assert.ok(css.includes("width:min(86vw,3600px)"));
  assert.ok(css.includes("scroll-snap-type:x mandatory"));
  assert.ok(css.includes("min-height:44px"));
  assert.ok(css.includes(".window-close { width:44px; height:44px; min-width:44px; min-height:44px; }"));
  assert.ok(css.includes("flex:0 0 44px"));
  assert.ok(css.includes("max-height:calc(100dvh - 76px - env(safe-area-inset-bottom))"));
});

test("blade launcher filters real apps, supports local favorites and keyboard navigation", () => {
  for (const marker of [
    'data-launch-channel="all"', 'data-launch-channel="favorites"',
    'data-launch-channel="creation"', 'data-launch-channel="games"',
    'data-launch-channel="media"', 'data-launch-channel="tools"',
    'data-launch-channel="system"', 'data-blade-action="open"',
    'data-blade-action="favorite"', 'data-blade-action="details"',
    'id="blade-running-count"', 'id="blade-details-open"'
  ]) {
    assert.ok(html.includes(marker), "missing blade launcher affordance: " + marker);
  }
  for (const marker of [
    "function getBladeAppIds()", "function renderBladeStrip(",
    "function toggleBladeFavorite(", "function openBladeDetails(",
    "function updateBladeRunningIndicators()", "BLADE_FAVORITES_KEY",
    'event.key === "ArrowRight"', 'event.key === "ArrowLeft"',
    'event.key.toLowerCase() === "a"', 'event.key.toLowerCase() === "x"',
    'event.key.toLowerCase() === "y"', "selectedCard.scrollIntoView"
  ]) {
    assert.ok(js.includes(marker), "missing launcher behavior: " + marker);
  }
  assert.ok(css.includes(".blade-card.is-selected"));
  assert.ok(css.includes(".blade-channel[aria-pressed=\"true\"]"));
  assert.ok(css.includes(".blade-dialog::backdrop"));
  assert.ok(css.includes("@media (max-width:390px)"));
  assert.ok(css.includes("@media (prefers-reduced-motion:reduce)"));
});

test("system panels expose approvals, permissions, recovery and local file inspection", () => {
  for (const marker of [
    "data-intent-form", "data-intent-preview", "approve-intent", "deny-intent",
    "data-capability", "save-recovery", "restore-recovery", "preview-update",
    "data-executable-file", "data-provenance-file", "data-power-profile",
    "data-setting", "data-extension-form", "data-archive-file", "data-beat-range",
    "Единая палитра DAK", "data-share-check"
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
  assert.equal(policy.desktop, "DAK");
  assert.equal(policy.product, "DAK");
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
  assert.ok(css.includes("@media(prefers-reduced-transparency:reduce)"));
  assert.ok(css.includes(".reduce-transparency"));
  assert.ok(css.includes("@keyframes duck-window-in"));
  assert.ok(css.includes("@keyframes duck-window-out"));
  assert.ok(css.includes(".app-window.is-closing"));
  assert.ok(js.includes("reducedTransparency"));
  assert.ok(js.includes("loadThemeDocument"));
  assert.ok(js.includes("prefersReducedMotion"));
});


const theme = JSON.parse(await readFile(new URL("../mora/theme.json", import.meta.url), "utf8"));
const manifest = JSON.parse(await readFile(new URL("../mora/manifest.webmanifest", import.meta.url), "utf8"));
const serviceWorker = await readFile(new URL("../mora/service-worker.js", import.meta.url), "utf8");
const native = await readFile(new URL("../mora/native/main.cpp", import.meta.url), "utf8");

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

test("DAK uses one accessible black, white and yellow DAK palette", () => {
  assert.equal(theme.schema, "mora.theme.v1");
  assert.equal(theme.defaultPalette, "duck");
  assert.deepEqual(Object.keys(theme.palettes), ["duck"]);
  const palette = theme.palettes.duck;
  assert.equal(palette.page, "#050505");
  assert.equal(palette.surface, "#101010");
  assert.equal(palette.text, "#FFFFFF");
  assert.equal(palette.brand, "#FFD700");
  assert.equal(palette.danger, "#E35D5B");
  assert.ok(contrastRatio(palette.text, palette.page) >= 7);
  assert.ok(contrastRatio(palette.text, palette.surface) >= 7);
  assert.ok(contrastRatio(palette.muted, palette.page) >= 4.5);
  assert.ok(contrastRatio(palette.onBrand, palette.brand) >= 4.5);
  assert.ok(contrastRatio(palette.onDanger, palette.danger) >= 4.5);
  for (const key of ["statusSuccess", "statusWarning", "statusError", "statusInfo"]) {
    assert.ok(contrastRatio(palette[key], palette.page) >= 4.5, key + " must remain legible");
  }
  assert.ok(contrastRatio(palette.onSecondaryAccent, palette.secondaryAccent) >= 4.5);
  assert.equal(manifest.name, "DAK Desktop — Ivan-VHS");
  assert.equal(manifest.theme_color, "#FFD700");
  assert.equal(manifest.background_color, "#050505");
  assert.ok(html.includes('name="theme-color" content="#FFD700"'));
  assert.ok(html.includes('id="mora-folds"'));
  assert.ok(html.includes('id="mora-fold-pattern"'));
  assert.ok(html.includes('Единая палитра DuckOS'));
  assert.ok(js.includes('"mora-commons": { name:'));
  assert.ok(css.includes(':root[data-theme="duck"]'));
  assert.ok(!/data-theme="(amber|dark|light)"/.test(css));
  assert.ok(css.includes("#FFD700"));
  assert.ok(css.includes(".commons-grid"));
  const allowedColors = new Set(
    Object.values(palette)
      .filter((color) => typeof color === "string" && /^#[0-9a-f]{6}$/i.test(color))
      .map((color) => color.toLowerCase())
  );
  const cssColors = [...css.matchAll(/#[0-9a-f]{6}/gi)].map((match) => match[0].toLowerCase());
  assert.ok(cssColors.every((color) => allowedColors.has(color)), "CSS uses only DAK palette colors");
  const inlineColors = [...html.matchAll(/#[0-9a-f]{6}/gi)].map((match) => match[0].toLowerCase());
  assert.ok(inlineColors.every((color) => allowedColors.has(color)), "HTML and SVG use only DAK palette colors");
  assert.ok(js.includes('document.documentElement.dataset.theme = "duck"'));
  assert.ok(js.includes('const DUCK_ACCENT = "#FFD700";'));
  assert.ok(icon.includes('stop-color="#ffd700"'));
  assert.ok(icon.includes('fill="#070707"'));
  assert.ok(!js.includes("nextTheme"));
  assert.ok(!js.includes("data-setup-theme"));
  assert.ok(!html.includes('data-action="toggle-theme"'));
  assert.ok(serviceWorker.includes("mora-shell-v10-independent-app-names"));
  assert.ok(serviceWorker.includes("./jora.js"));
  assert.ok(js.includes("composeJoraRequest"));
  assert.ok(js.includes("Формула вашего приложения"));
  assert.ok(js.includes('data-action="jora-compose"'));
  assert.ok(js.includes('data-action="jora-export"'));
  assert.ok(js.includes("data-jora-name-style"));
  assert.ok(js.includes("data-jora-app-name"));
  assert.ok(jora.includes("no_platform_brand_in_application_name"));
  assert.ok(jora.includes("application_name_policy"));
  assert.ok(js.includes('pattern="^(?!.*[Jj][Oo][Rr][Aa]).+$"'));
  assert.ok(js.includes("Другие варианты названия"));
  assert.ok(js.includes("data-jora-objective"));
  assert.ok(js.includes("data-jora-graph-seed"));
  assert.ok(css.includes(".jora-graph-fieldset"));
  assert.ok(js.includes("лучшей оценкой совместимости") || js.includes("лучший граф по целевой метрике"));
  assert.equal(registry.built_in_apps.find((app) => app.id === "mora-commons").name, "Jora");
  assert.ok(serviceWorker.includes("./commons-catalog.js"));
  assert.ok(serviceWorker.includes("./core.js"));
  assert.ok(serviceWorker.includes("self.location.origin"));
});


test("glass materials preserve readable layering and accessibility fallbacks", () => {
  assert.equal(theme.materials.backgroundGlass.fill, "#070707");
  assert.equal(theme.materials.interactiveSurface.blurPx, 0);
  assert.equal(theme.materials.maxNestedLayers, 2);
  assert.ok(theme.materials.backgroundGlass.blurPx >= theme.materials.contentGlass.blurPx);
  assert.equal(theme.powerProfiles.saver.maxBlurPx, 0);
  assert.equal(theme.accessibility.reducedTransparencySupported, true);
  assert.equal(theme.accessibility.reducedMotionSupported, true);
  assert.ok(contrastRatio(palette.text, palette.page) >= 7);
  assert.ok(contrastRatio(palette.onBrand, palette.brand) >= 4.5);
  assert.ok(contrastRatio(palette.onDanger, palette.danger) >= 4.5);
});
