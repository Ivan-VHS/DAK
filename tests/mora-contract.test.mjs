import test from "node:test";
import assert from "node:assert/strict";
import { readFile } from "node:fs/promises";

const root = new URL("../", import.meta.url);
const read = async (path) => readFile(new URL(path, root), "utf8");
const html = await read("ecosystem/mora/index.html");
const css = await read("ecosystem/mora/styles.css");
const js = await read("ecosystem/mora/app.js");
const core = await read("ecosystem/mora/core.js");
const registry = JSON.parse(await read("mora/apps.json"));
const policy = JSON.parse(await read("ecosystem/mora/system-policy.json"));
const manifest = JSON.parse(await read("ecosystem/mora/manifest.webmanifest"));
const serviceWorker = await read("ecosystem/mora/service-worker.js");
const nativeMain = await read("mora/native/main.cpp");
const nativeSettings = await read("mora/native/settings_center.cpp");
const nativeHeader = await read("mora/native/settings_center.h");
const catalogIds = registry.built_in_apps.map((app) => app.id);

test("Mora application catalogue registers the complete Settings Center", () => {
  assert.equal(registry.schema_version, "1.5.0");
  assert.ok(catalogIds.includes("settings"));
  assert.equal(new Set(catalogIds).size, catalogIds.length);
  const entry = registry.built_in_apps.find((app) => app.id === "settings");
  assert.equal(entry.execution_surface, "mora-panel");
  assert.match(entry.panel, /^mora\/app\.js#settings$/u);
  assert.equal(entry.domain, "system-settings");
  const service = registry.system_services.find((item) => item.id === "settings-center");
  assert.ok(service);
  assert.match(service.maturity, /partial/u);
  assert.match(service.scope, /13-domain/u);
  assert.ok(registry.system_services.length >= 15);
});

test("browser Mora exposes Settings beside the Control quick panel", () => {
  assert.ok(html.includes('data-app="settings"'));
  assert.ok(html.includes('data-app="workspace"'));
  assert.ok(html.includes("Настройки"));
  assert.ok(html.includes("Control"));
  assert.ok(js.includes('settings: { name: "Настройки"'));
  assert.ok(js.includes("initializeSettingsCenter"));
  assert.ok(core.includes('"settings"'));
  assert.ok(core.includes("параметр(ы|ов)?\\s+систем"));
  assert.ok(html.includes('id="system-app-grid"'));
  assert.ok(html.includes('aria-label="Панель приложений"'));
});

test("Mora Settings Center is cached for offline use and its provider boundary is explicit", () => {
  assert.ok(serviceWorker.includes("mora-shell-v12-settings-center"));
  assert.ok(serviceWorker.includes('"./settings-center.js"'));
  assert.ok(policy.capabilities.settings_center);
  assert.equal(policy.capabilities.settings_center.maturity, "partial");
  assert.match(policy.capabilities.settings_center.scope, /privileged host OS, kernel, driver, firmware/u);
  assert.ok(js.includes("powerProfile: preferences.powerProfile"));
  assert.ok(js.includes("preferences.permissions[capability]"));
});

test("native Qt Mora opens the dedicated Settings Center from its app catalogue", () => {
  assert.ok(nativeMain.includes('#include "settings_center.h"'));
  assert.ok(nativeMain.includes("SettingsCenterDialog dialog"));
  assert.ok(nativeMain.includes("itemActivated"));
  assert.ok(nativeMain.includes('QStringLiteral("settings")'));
  assert.ok(nativeSettings.includes("makeSettingsCatalog"));
  assert.ok(nativeSettings.includes("QSettings"));
  assert.ok(nativeSettings.includes("dak_settings_resolve"));
  assert.ok(nativeHeader.includes("class SettingsCenterDialog"));
});

test("the settings policy uses the declared four-scope order and fails closed", async () => {
  const contract = await read("foundation/settings_contract.h");
  const implementation = await read("foundation/settings_contract.c");
  const tests = await read("tests/test_settings_contract.c");
  for (const scope of ["POLICY", "SYSTEM", "USER_SESSION", "APP_PROFILE"]) {
    assert.ok(contract.includes("DAK_SETTINGS_SCOPE_" + scope));
  }
  assert.ok(implementation.includes("candidate->present && !candidate->valid"));
  assert.ok(implementation.includes("seen[scope_index]"));
  assert.ok(tests.includes("test_policy_scope_wins_independent_of_input_order"));
  assert.ok(tests.includes("test_invalid_high_priority_value_fails_closed"));
});

test("the Settings Center covers all 13 domains and bounds profile persistence", async () => {
  const module = await read("ecosystem/mora/settings-center.js");
  const tests = await read("tests/settings_center.test.mjs");
  assert.ok(module.includes("SETTINGS_DOMAINS"));
  assert.ok(module.includes("SETTINGS_MAX_BYTES = 256 * 1024"));
  assert.ok(module.includes("MAX_SNAPSHOTS = 20"));
  assert.ok(module.includes("MAX_EVENTS = 100"));
  assert.ok(module.includes("function settingsWarnings"));
  assert.ok(module.includes("export function resolveSettingsScopes"));
  assert.ok(tests.includes('assert.equal(summary.domains, 13)'));
});

test("the Mora desktop remains self-contained, responsive and DAK branded", () => {
  assert.ok(!/<script[^>]+src=["']https?:/i.test(html));
  assert.ok(!/<link[^>]+href=["']https?:/i.test(html));
  assert.ok(css.includes("@media (max-width:760px)"));
  assert.ok(css.includes("prefers-reduced-motion"));
  assert.ok(css.includes(".reduce-motion"));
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

test("DAK uses one accessible black, white and yellow DAK palette", () => {
  assert.equal(theme.schema, "mora.theme.v1");
  assert.equal(theme.defaultPalette, "DAK");
  assert.deepEqual(Object.keys(theme.palettes), ["DAK"]);
  const palette = theme.palettes.DAK;
  assert.equal(palette.page, "#050505");
  assert.equal(palette.surface, "#101010");
  assert.equal(palette.text, "#FFFFFF");
  assert.equal(palette.brand, "#FFD700");
  assert.equal(palette.danger, "#E35D5B");
  assert.ok(contrastRatio(palette.text, palette.page) >= 7);
  assert.ok(contrastRatio(palette.onBrand, palette.brand) >= 4.5);
  assert.ok(contrastRatio(palette.onSecondaryAccent, palette.secondaryAccent) >= 4.5);
  assert.equal(manifest.name, "DAK Desktop — Ivan-VHS");
  assert.equal(manifest.theme_color, "#FFD700");
  assert.equal(manifest.background_color, "#050505");
  assert.ok(html.includes('name="theme-color" content="#FFD700"'));
  assert.ok(html.includes('id="mora-folds"'));
  assert.ok(html.includes('id="mora-fold-pattern"'));
  assert.ok(html.includes('Единая палитра DAK'));
  assert.ok(html.includes('data-app="mora-commons"'));
  assert.ok(css.includes(':root[data-theme="DAK"]'));
  assert.ok(!/data-theme="(amber|dark|light)"/.test(css));
  assert.ok(css.includes("#FFD700"));
  assert.ok(css.includes(".commons-grid"));
  const allowedColors = new Set([
    "#050505", "#101010", "#171717", "#343434", "#2B2200",
    "#A6A6A6", "#E5E5E5", "#FFFFFF", "#FFD700", "#FFE6A3"
  ].map((color) => color.toLowerCase()));
  const cssColors = [...css.matchAll(/#[0-9a-f]{6}/gi)].map((match) => match[0].toLowerCase());
  assert.ok(cssColors.every((color) => allowedColors.has(color)), "CSS uses only DAK palette colors");
  const inlineColors = [...html.matchAll(/#[0-9a-f]{6}/gi)].map((match) => match[0].toLowerCase());
  assert.ok(inlineColors.every((color) => allowedColors.has(color)), "HTML and SVG use only DAK palette colors");
  assert.ok(js.includes('document.documentElement.dataset.theme = "DAK"'));
  assert.ok(!js.includes("nextTheme"));
  assert.ok(!js.includes("data-setup-theme"));
  assert.ok(!html.includes('data-action="toggle-theme"'));
  assert.ok(serviceWorker.includes("mora-shell-v9-ecosystem"));
  assert.ok(serviceWorker.includes("./local-store.js"));
  assert.ok(serviceWorker.includes("./commons-catalog.js"));
  assert.ok(serviceWorker.includes("./core.js"));
  assert.ok(serviceWorker.includes("self.location.origin"));
});
