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

const appIds = [
  "cockos", "kavun", "kabon", "gloverty", "po", "illidia", "unify",
  "mora-ai", "security", "updates", "runtime", "workspace", "provenance", "mora-boost", "mora-commons"
];

test("desktop exposes seven first-party apps and eight system tools", () => {
  for (const id of appIds) {
    const matches = html.match(new RegExp('data-app="' + id + '"', "g")) || [];
    assert.ok(matches.length >= 1, id + " is missing from the desktop");
    const appKey = ["mora-ai", "mora-boost", "mora-commons"].includes(id) ? '"' + id + '":' : id + ":";
    assert.ok(js.includes(appKey), id + " must have a panel definition");
  }
  for (const id of appIds.slice(0, 7)) {
    const matches = html.match(new RegExp('data-app="' + id + '"', "g")) || [];
    assert.ok(matches.length >= 2, id + " must remain available from desktop and dock/widget");
  }
  assert.deepEqual(registry.built_in_apps.map((app) => app.id), appIds);
  assert.equal(registry.system_services.length, 9);
});

test("required dashboard surfaces and launch affordances are present", () => {
  for (const id of ["hero-clock", "hero-date", "active-app", "app-grid", "system-app-grid", "window-layer", "toast"]) {
    assert.ok(html.includes('id="' + id + '"'), id + " is missing");
  }
  assert.ok(html.includes('aria-label="Панель приложений"'));
  assert.ok(html.includes('data-app="workspace"'));
  assert.ok(html.includes("status-control"));
});

test("system panels expose approvals, permissions, recovery and local file inspection", () => {
  for (const marker of [
    "data-intent-form", "data-intent-preview", "approve-intent", "deny-intent",
    "data-capability", "save-recovery", "restore-recovery", "preview-update",
    "data-executable-file", "data-provenance-file", "data-power-profile",
    "data-setting", "NEWS_API", "data-news-status", "refresh-news", "horizonFeatures", "os-run"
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

test("Mora exposes one accessible black, white and yellow DuckOS palette", () => {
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
  assert.ok(html.includes('id="mora-folds"'));
  assert.ok(html.includes('id="mora-fold-pattern"'));
  assert.ok(css.includes(':root[data-theme="amber"]'));
  assert.ok(css.includes("repeating-linear-gradient(90deg"));
  assert.ok(css.includes("Mora Amber — final visual pass"));
  assert.ok(css.includes(".app-grid::before"));
  assert.ok(css.includes(".dock-wrap::before"));
  assert.ok(css.includes("#526347"));
  assert.ok(js.includes('const nextTheme = { amber: "dark", dark: "light", light: "amber" }'));
  assert.ok(serviceWorker.includes("mora-shell-v6-native-host"));
  assert.ok(serviceWorker.includes('"./host-bridge.js"'));
  assert.ok(serviceWorker.includes('"./shell.js"'));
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
