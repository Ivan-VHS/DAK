import test from "node:test";
import assert from "node:assert/strict";
import { readFile } from "node:fs/promises";
import {
  SHELL_CONTROL_FIELDS,
  SHELL_CONTROL_STORAGE_KEY,
  applyResolvedShellConfig,
  createDefaultShellControlConfig,
  detectShellEnvironment,
  exportShellControlConfig,
  loadShellControlConfig,
  normalizeShellControlConfig,
  resolveShellControlConfig,
  saveShellControlConfig,
  updateShellControlConfig
} from "../ecosystem/mora/shell-control.js";

function makeStorage(initial = {}) {
  const values = new Map(Object.entries(initial));
  return {
    getItem(key) { return values.has(key) ? values.get(key) : null; },
    setItem(key, value) { values.set(key, String(value)); },
    removeItem(key) { values.delete(key); }
  };
}

test("default MORA shell control is versioned and automatic", () => {
  const config = createDefaultShellControlConfig();
  assert.equal(config.schema, "mora.shell-control.v1");
  assert.equal(config.mode, "auto");
  assert.equal(config.profile, "classic");
  assert.equal(resolveShellControlConfig(config, { width: 1440 }).layout, "desktop");
});

test("normalization rejects unknown enums and lock fields", () => {
  const config = normalizeShellControlConfig({
    mode: "root",
    profile: "custom-css",
    selections: { theme: "rainbow", layout: "phone" },
    locks: ["theme", "arbitrary-command"]
  });
  assert.equal(config.mode, "auto");
  assert.equal(config.profile, "classic");
  assert.equal(config.selections.theme, "auto");
  assert.equal(config.selections.layout, "auto");
  assert.deepEqual(config.locks, ["theme"]);
});

test("automatic layout follows viewport width rather than device labels", () => {
  const config = createDefaultShellControlConfig();
  assert.equal(resolveShellControlConfig(config, { width: 599 }).layout, "mobile");
  assert.equal(resolveShellControlConfig(config, { width: 600 }).layout, "tablet");
  assert.equal(resolveShellControlConfig(config, { width: 839 }).layout, "tablet");
  assert.equal(resolveShellControlConfig(config, { width: 840 }).layout, "desktop");
});

test("automatic mode derives theme from system appearance", () => {
  const config = createDefaultShellControlConfig();
  assert.equal(resolveShellControlConfig(config, { colorScheme: "light" }).theme, "light");
  assert.equal(resolveShellControlConfig(config, { colorScheme: "dark" }).theme, "dark");
});

test("automatic mode selects touch-first navigation and windows", () => {
  const config = createDefaultShellControlConfig();
  const resolved = resolveShellControlConfig(config, { width: 390, coarsePointer: true });
  assert.equal(resolved.navigation, "bottom");
  assert.equal(resolved.windowing, "single");
  assert.equal(resolved.density, "compact");
  assert.equal(resolved.material, "matte");
});

test("manual mode applies concrete user selections", () => {
  const config = updateShellControlConfig(createDefaultShellControlConfig(), {
    mode: "manual",
    profile: "sovereign",
    selections: {
      theme: "light", layout: "desktop", density: "relaxed",
      navigation: "classic", windowing: "floating", material: "solid", motion: "full",
      wallpaper: "minimal", icons: "outline", typography: "large",
      windowChrome: "minimal", dockPosition: "left", dockSize: "large", inputMode: "hybrid"
    }
  });
  const resolved = resolveShellControlConfig(config, { width: 390, reducedMotion: false });
  assert.equal(resolved.profile, "sovereign");
  assert.equal(resolved.theme, "light");
  assert.equal(resolved.layout, "desktop");
  assert.equal(resolved.density, "relaxed");
  assert.equal(resolved.navigation, "classic");
  assert.equal(resolved.wallpaper, "minimal");
  assert.equal(resolved.icons, "outline");
  assert.equal(resolved.typography, "large");
  assert.equal(resolved.windowChrome, "minimal");
  assert.equal(resolved.dockPosition, "left");
  assert.equal(resolved.dockSize, "large");
  assert.equal(resolved.inputMode, "hybrid");
});

test("hybrid mode locks chosen fields while adapting unlocked fields", () => {
  const config = updateShellControlConfig(createDefaultShellControlConfig(), {
    mode: "hybrid",
    selections: { theme: "dark", density: "relaxed", layout: "desktop" },
    locks: ["theme", "density"]
  });
  const resolved = resolveShellControlConfig(config, { width: 390, colorScheme: "light" });
  assert.equal(resolved.theme, "dark");
  assert.equal(resolved.density, "relaxed");
  assert.equal(resolved.layout, "mobile");
  assert.equal(resolved.navigation, "bottom");
  assert.equal(resolved.sourceByField.theme, "manual");
  assert.equal(resolved.sourceByField.layout, "automatic");
});

test("system accessibility preferences override visual preferences", () => {
  const config = updateShellControlConfig(createDefaultShellControlConfig(), {
    mode: "manual",
    selections: { motion: "full", material: "glass" }
  });
  const resolved = resolveShellControlConfig(config, {
    width: 1440, reducedMotion: true, reducedTransparency: true
  });
  assert.equal(resolved.motion, "reduced");
  assert.equal(resolved.material, "solid");
});

test("configuration persistence round-trips and recovers from malformed storage", () => {
  const storage = makeStorage();
  const config = updateShellControlConfig(createDefaultShellControlConfig(), {
    mode: "hybrid",
    locks: ["theme", "windowing"],
    selections: { theme: "dark", windowing: "tiled" }
  });
  assert.equal(saveShellControlConfig(config, storage), true);
  const restored = loadShellControlConfig(storage);
  assert.equal(restored.mode, "hybrid");
  assert.deepEqual(restored.locks, ["theme", "windowing"]);
  assert.equal(restored.selections.windowing, "tiled");

  const corrupt = makeStorage({ [SHELL_CONTROL_STORAGE_KEY]: "{broken" });
  assert.equal(loadShellControlConfig(corrupt).mode, "auto");
  assert.equal(saveShellControlConfig(config, null), false);
});

test("shell application writes resolved presentation attributes only", () => {
  const root = { dataset: {}, style: { setProperty(name, value) { this.last = [name, value]; } } };
  const resolved = resolveShellControlConfig(createDefaultShellControlConfig(), { width: 390, colorScheme: "light" });
  assert.equal(applyResolvedShellConfig(root, resolved), true);
  assert.equal(root.dataset.moraLayout, "mobile");
  assert.equal(root.dataset.moraTheme, "light");
  assert.deepEqual(root.style.last, ["--mora-viewport-width", "390px"]);
  assert.equal(applyResolvedShellConfig({}, resolved), false);
});

test("profile export is data-only", () => {
  const serialized = exportShellControlConfig(createDefaultShellControlConfig());
  assert.equal(JSON.parse(serialized).schema, "mora.shell-control.v1");
  assert.equal(serialized.includes("<script"), false);
});

test("environment detection safely defaults without browser APIs", () => {
  const environment = detectShellEnvironment(null);
  assert.equal(environment.width, 1024);
  assert.equal(environment.height, 768);
  assert.equal(environment.reducedMotion, false);
});

test("automatic visual layers follow the selected MORA character profile", () => {
  const config = updateShellControlConfig(createDefaultShellControlConfig(), { profile: "tactical" });
  const resolved = resolveShellControlConfig(config, { width: 1280, coarsePointer: false, finePointer: true });
  assert.equal(resolved.wallpaper, "graphite");
  assert.equal(resolved.windowChrome, "compact");
  assert.equal(resolved.icons, "classic");
  assert.equal(resolved.typography, "standard");
  assert.equal(resolved.inputMode, "pointer");
  assert.equal(resolved.dockPosition, "bottom");
});

test("hybrid mode can lock a custom wallpaper while input mode remains adaptive", () => {
  const config = updateShellControlConfig(createDefaultShellControlConfig(), {
    mode: "hybrid",
    profile: "explorer",
    selections: { wallpaper: "minimal", inputMode: "touch" },
    locks: ["wallpaper"]
  });
  const resolved = resolveShellControlConfig(config, { width: 390, coarsePointer: true });
  assert.equal(resolved.wallpaper, "minimal");
  assert.equal(resolved.inputMode, "touch");
  assert.equal(resolved.sourceByField.wallpaper, "manual");
  assert.equal(resolved.sourceByField.inputMode, "automatic");
});

test("the JSON Schema and resolver expose the same complete shell-control field set", async () => {
  const schema = JSON.parse(await readFile(new URL("../schemas/mora-shell-control.v1.schema.json", import.meta.url), "utf8"));
  assert.deepEqual(schema.properties.selections.required, SHELL_CONTROL_FIELDS);
  assert.deepEqual(Object.keys(schema.properties.selections.properties), SHELL_CONTROL_FIELDS);
  assert.deepEqual(schema.properties.locks.items.enum, SHELL_CONTROL_FIELDS);
});

test("MORA Control presents all fourteen independent shell fields", async () => {
  const app = await readFile(new URL("../ecosystem/mora/app.js", import.meta.url), "utf8");
  assert.ok(app.includes("SHELL_CONTROL_FIELDS.map(shellChoiceGroup).join(\"\")"));
  assert.equal(app.includes('["theme", "layout", "density", "navigation", "windowing", "material", "motion"].map(shellChoiceGroup)'), false);
});

test("DAK ANTHEM mobile tokens provide Today, softkey and modern input geometry", async () => {
  const css = await readFile(new URL("../mobile/anthem.tokens.css", import.meta.url), "utf8");
  for (const token of [
    "--anthem-metal-edge", ".anthem-system-rail", ".anthem-today-hero",
    ".anthem-commandbar", ".anthem-softkey", ".anthem-module-tab",
    "env(safe-area-inset-bottom", "prefers-reduced-transparency:reduce"
  ]) assert.ok(css.includes(token), "missing DAK ANTHEM mobile UI token: " + token);
  assert.ok(css.includes("--anthem-softkey-height: 48px"));
});
