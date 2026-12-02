import test from "node:test";
import assert from "node:assert/strict";
import { readFile } from "node:fs/promises";

const html = await readFile(new URL("../mora/index.html", import.meta.url), "utf8");
const css = await readFile(new URL("../mora/styles.css", import.meta.url), "utf8");
const amberCss = await readFile(new URL("../mora/amber.css", import.meta.url), "utf8");
const serviceWorker = await readFile(new URL("../mora/service-worker.js", import.meta.url), "utf8");
const theme = JSON.parse(await readFile(new URL("../mora/theme.json", import.meta.url), "utf8"));
const js = await readFile(new URL("../mora/app.js", import.meta.url), "utf8");
const shellJs = await readFile(new URL("../mora/shell.js", import.meta.url), "utf8");
const hostBridgeJs = await readFile(new URL("../mora/host-bridge.js", import.meta.url), "utf8");
const registry = JSON.parse(await readFile(new URL("../mora/apps.json", import.meta.url), "utf8"));
const policy = JSON.parse(await readFile(new URL("../mora/system-policy.json", import.meta.url), "utf8"));

const coreAppIds = ["cockos", "kavun", "kabon", "gloverty", "po", "illidia", "unify"];
const extensionAppIds = [
  "sestem", "setupup", "orriganize", "abriganza", "olaab", "concrete-thump",
  "seu-beu", "love-il", "poi", "poi-2", "po-2", "gamecharager", "exedotexe"
];
const systemAppIds = [
  "mora-ai", "security", "updates", "runtime", "workspace", "provenance", "mora-boost", "system-apps"
];
const catalogAppIds = ["mora-commons"];
const appIds = [...coreAppIds, ...extensionAppIds, ...systemAppIds, ...catalogAppIds];

test("desktop exposes 20 first-party apps, Mora Commons and seven system tools", () => {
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
  for (const name of ["Sestem", "SetupUP", "Orriganize", "Abriganza", "Olaab",
    "Concrete Thump", "Seu-Beu", "Love-IL", "Poi", "Poi-2", "Po-2", "GameCharager", "EXEdotEXE"]) {
    assert.ok(html.includes(name) || js.includes(name), name + " label is missing");
  }
});

test("required dashboard surfaces and launch affordances are present", () => {
  for (const id of ["hero-clock", "hero-date", "active-app", "app-grid", "system-app-grid", "window-layer", "toast"]) {
    assert.ok(html.includes('id="' + id + '"'), id + " is missing");
  }
  assert.ok(html.includes('aria-label="Панель приложений"'));
  assert.ok(html.includes('data-app="workspace"'));
  assert.ok(html.includes("status-control"));
  assert.ok(html.includes('data-app="desktop"'));
  assert.ok(js.includes('case "desktop":'));
  assert.equal(policy.capabilities.desktop_optimizer.maturity, "partial");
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
  assert.ok(js.includes("initDesktopShell"), "the main Mora app must initialize the desktop shell");
  assert.ok(shellJs.includes('event.key.toLowerCase() === "k"'), "Ctrl+K belongs to the desktop shell command palette");
  assert.ok(shellJs.includes('command === "/open"'), "the command palette must support opening an application by id");
  assert.ok(shellJs.includes("WORKSPACES"), "virtual workspaces must be owned by the desktop shell");
});

test("shell policy keeps prototype and native-service maturity separate", () => {
  assert.equal(policy.desktop, "Mora");
  assert.equal(policy.product, "DuckOS");
  assert.equal(policy.capabilities.local_ai_and_npu.maturity, "planned");
  assert.equal(policy.capabilities.immutable_updates.maturity, "planned");
  assert.equal(policy.capabilities.compatibility.maturity, "partial");
  assert.equal(policy.capabilities.newsroom.maturity, "implemented");
  assert.equal(policy.capabilities.windows_runtime.maturity, "partial");
  assert.equal(policy.capabilities.reaper_native_contracts.maturity, "partial");
  assert.equal(policy.capabilities.build_manifest_tools.maturity, "implemented");
  assert.ok(policy.capabilities.zero_trust_permissions.scope.includes("no kernel enforcement"));
  assert.equal(policy.capabilities.hardware_inventory.maturity, "partial");
  assert.equal(policy.capabilities.driver_update_install.maturity, "partial");
  assert.equal(policy.capabilities.firmware_access.maturity, "partial");
  assert.ok(policy.capabilities.firmware_access.scope.includes("read-only"));
});

test("the desktop remains self-contained and responsive", () => {
  assert.ok(!/<script[^>]+src=["']https?:/i.test(html));
  assert.ok(!/<link[^>]+href=["']https?:/i.test(html));
  assert.ok(css.includes("@media (max-width:760px)"));
  assert.ok(css.includes("backdrop-filter"));
  assert.ok(css.includes("prefers-reduced-motion"));
  assert.ok(css.includes(".reduce-motion"));
  assert.ok(html.includes('href="amber.css"'));
  assert.ok(amberCss.includes("#d58b3d"));
  assert.ok(amberCss.includes('data-theme="light"'));
  assert.ok(amberCss.includes("wallpaper.svg"));
  assert.equal(theme.name, "Mora Amber");
  assert.equal(theme.palettes.dark.brand, "#D58B3D");
  assert.equal(theme.palettes.light.brand, "#8A4F1C");
  assert.ok(serviceWorker.includes("mora-shell-v3"));
  assert.ok(serviceWorker.includes("./wallpaper.svg"));
  assert.ok(js.includes('data-action="toggle-theme"'));
  assert.ok(js.includes("NEWS_API"));
});


const theme = JSON.parse(await readFile(new URL("../mora/theme.json", import.meta.url), "utf8"));
const manifest = JSON.parse(await readFile(new URL("../mora/manifest.webmanifest", import.meta.url), "utf8"));
const serviceWorker = await readFile(new URL("../mora/service-worker.js", import.meta.url), "utf8");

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
  assert.equal(palette.page, "#080808");
  assert.equal(palette.surface, "#151515");
  assert.equal(palette.text, "#FFFFFF");
  assert.equal(palette.brand, "#FFD400");
  assert.equal(palette.danger, "#FFD400");
  assert.ok(contrastRatio(palette.text, palette.page) >= 7);
  assert.ok(contrastRatio(palette.onBrand, palette.brand) >= 4.5);
  assert.ok(contrastRatio(palette.onSecondaryAccent, palette.secondaryAccent) >= 4.5);
  assert.equal(manifest.name, "Mora — DuckOS Desktop");
  assert.equal(manifest.theme_color, "#FFD400");
  assert.equal(manifest.background_color, "#080808");
  assert.ok(html.includes('name="theme-color" content="#FFD400"'));
  assert.ok(html.includes('id="mora-folds"'));
  assert.ok(html.includes('id="mora-fold-pattern"'));
  assert.ok(html.includes('Единая палитра DuckOS'));
  assert.ok(html.includes('data-app="mora-commons"'));
  assert.ok(css.includes(':root[data-theme="duck"]'));
  assert.ok(!/data-theme="(amber|dark|light)"/.test(css));
  assert.ok(css.includes("#FFD400"));
  assert.ok(css.includes(".commons-grid"));
  const allowedColors = new Set([
    "#080808", "#151515", "#242424", "#3A3A3A", "#3A3100",
    "#A6A6A6", "#E5E5E5", "#FFFFFF", "#FFD400", "#FFE45C"
  ].map((color) => color.toLowerCase()));
  const cssColors = [...css.matchAll(/#[0-9a-f]{6}/gi)].map((match) => match[0].toLowerCase());
  assert.ok(cssColors.every((color) => allowedColors.has(color)), "CSS uses only Duck palette colors");
  const inlineColors = [...html.matchAll(/#[0-9a-f]{6}/gi)].map((match) => match[0].toLowerCase());
  assert.ok(inlineColors.every((color) => allowedColors.has(color)), "HTML and SVG use only Duck palette colors");
  assert.ok(js.includes('document.documentElement.dataset.theme = "duck"'));
  assert.ok(!js.includes("nextTheme"));
  assert.ok(!js.includes("data-setup-theme"));
  assert.ok(!html.includes('data-action="toggle-theme"'));
  assert.ok(serviceWorker.includes("mora-shell-v7-duck-palette"));
  assert.ok(serviceWorker.includes("./commons-catalog.js"));
  assert.ok(serviceWorker.includes("./core.js"));
  assert.ok(serviceWorker.includes("self.location.origin"));
});


test("Mora exposes the authenticated local Native Host panel", () => {
  for (const marker of [
    'id="native-host-connect"',
    'id="native-host-state"',
    'id="native-host-dialog"',
    'data-native-host-action="drivers"',
    'data-native-host-action="sessions"',
    'data-native-host-action="terminal"',
    'id="native-host-command"',
    'id="native-host-output"'
  ]) {
    assert.ok(html.includes(marker), "missing native host surface: " + marker);
  }
  assert.ok(js.includes("initNativeHostBridge"));
  assert.ok(hostBridgeJs.includes("sessionStorage"));
  assert.ok(hostBridgeJs.includes('credentials: "omit"'));
  assert.ok(hostBridgeJs.includes('"/v1/rpc"'));
  assert.ok(hostBridgeJs.includes('new Set(["127.0.0.1", "localhost", "[::1]"])'));
});
