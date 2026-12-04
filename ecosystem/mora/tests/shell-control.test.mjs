import test from "node:test";
import assert from "node:assert/strict";
import {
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
} from "../shell-control.js";

function makeStorage(initial = {}) {
  const values = new Map(Object.entries(initial));
  return {
    getItem(key) { return values.has(key) ? values.get(key) : null; },
    setItem(key, value) { values.set(key, String(value)); },
    removeItem(key) { values.delete(key); }
  };
}

test("default MORA shell control is versioned, automatic and canonical", () => {
  const config = createDefaultShellControlConfig();
  assert.equal(config.schema, "mora.shell-control.v1");
  assert.equal(config.mode, "auto");
  assert.equal(config.profile, "classic");
  assert.equal(resolveShellControlConfig(config, { width: 1440 }).layout, "desktop");
});

test("normalization rejects unknown enums and unknown lock fields", () => {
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

test("automatic mode derives theme from the OS appearance preference", () => {
  const config = createDefaultShellControlConfig();
  assert.equal(resolveShellControlConfig(config, { colorScheme: "light" }).theme, "light");
  assert.equal(resolveShellControlConfig(config, { colorScheme: "dark" }).theme, "dark");
});

test("automatic mode selects touch-first and window policies for narrow windows", () => {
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
      theme: "light",
      layout: "desktop",
      density: "relaxed",
      navigation: "classic",
      windowing: "floating",
      material: "solid",
      motion: "full"
    }
  });
  const resolved = resolveShellControlConfig(config, { width: 390, reducedMotion: false });
  assert.equal(resolved.profile, "sovereign");
  assert.equal(resolved.theme, "light");
  assert.equal(resolved.layout, "desktop");
  assert.equal(resolved.density, "relaxed");
  assert.equal(resolved.navigation, "classic");
});

test("hybrid mode locks chosen fields and adapts all unlocked fields", () => {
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

test("OS accessibility preferences override shell presentation choices", () => {
  const config = updateShellControlConfig(createDefaultShellControlConfig(), {
    mode: "manual",
    selections: { motion: "full", material: "glass" }
  });
  const resolved = resolveShellControlConfig(config, {
    width: 1440,
    reducedMotion: true,
    reducedTransparency: true
  });
  assert.equal(resolved.motion, "reduced");
  assert.equal(resolved.material, "solid");
});

test("configuration persistence tolerates invalid storage and round-trips valid state", () => {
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

test("shell application writes only the resolved presentation attributes", () => {
  const root = { dataset: {}, style: { setProperty(name, value) { this.last = [name, value]; } } };
  const resolved = resolveShellControlConfig(createDefaultShellControlConfig(), {
    width: 390,
    colorScheme: "light"
  });
  assert.equal(applyResolvedShellConfig(root, resolved), true);
  assert.equal(root.dataset.moraLayout, "mobile");
  assert.equal(root.dataset.moraTheme, "light");
  assert.deepEqual(root.style.last, ["--mora-viewport-width", "390px"]);
  assert.equal(applyResolvedShellConfig({}, resolved), false);
});

test("exported shell configuration contains data only and no executable payload", () => {
  const serialized = exportShellControlConfig(createDefaultShellControlConfig());
  const parsed = JSON.parse(serialized);
  assert.equal(parsed.schema, "mora.shell-control.v1");
  assert.equal(serialized.includes("<script"), false);
});

test("environment detection is safe when browser APIs are unavailable", () => {
  const environment = detectShellEnvironment(null);
  assert.equal(environment.width, 1024);
  assert.equal(environment.height, 768);
  assert.equal(environment.reducedMotion, false);
});
