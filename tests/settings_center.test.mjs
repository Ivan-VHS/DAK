import test from "node:test";
import assert from "node:assert/strict";
import {
  SETTINGS_STORAGE_KEY,
  SETTINGS_MAX_BYTES,
  SETTINGS_DOMAINS,
  createDefaultSettingsDocument,
  createSettingsCenterStore,
  getSettingsCatalog,
  normalizeSettingsDocument,
  resolveSettingsScopes,
  searchSettings,
  settingsCatalogSummary,
  validateSettingsDocument
} from "../ecosystem/mora/settings-center.js";

class MemoryStorage {
  constructor() { this.values = new Map(); }
  getItem(key) { return this.values.has(key) ? this.values.get(key) : null; }
  setItem(key, value) { this.values.set(key, String(value)); }
}

test("catalog contains all 13 specified settings domains and unique stable parameter IDs", () => {
  const summary = settingsCatalogSummary();
  assert.equal(summary.domains, 13);
  assert.equal(SETTINGS_DOMAINS.length, 13);
  const catalog = getSettingsCatalog();
  assert.ok(catalog.length >= 90);
  assert.equal(new Set(catalog.map((item) => item.id)).size, catalog.length);
  assert.ok(catalog.every((item) => item.scope && item.title && item.description && item.impact));
});

test("default settings document contains bounded named workload profiles and valid parameters", () => {
  const document = createDefaultSettingsDocument();
  assert.equal(validateSettingsDocument(document), true);
  assert.equal(document.activeProfile, "work");
  assert.ok(Object.hasOwn(document.profiles, "audio"));
  assert.ok(Object.hasOwn(document.profiles, "games"));
});

test("search finds parameters by synonyms, descriptions, ID and domain", () => {
  assert.ok(searchSettings("DNS").some((item) => item.id === "network.dnsPrimary"));
  assert.ok(searchSettings("DPI").some((item) => item.id === "display.scale"));
  assert.ok(searchSettings("микрофон").some((item) => item.domainId === "sound"));
  assert.ok(searchSettings("обновления", "applications").length > 0);
});

test("scope resolution honours policy priority and rejects malformed or invalid higher values", () => {
  const result = resolveSettingsScopes([
    { scope: "profile", present: true, valid: true },
    { scope: "user", present: true, valid: true },
    { scope: "system", present: true, valid: true },
    { scope: "policy", present: true, valid: true }
  ]);
  assert.equal(result.scope, "policy");
  assert.equal(resolveSettingsScopes([
    { scope: "policy", present: true, valid: false },
    { scope: "user", present: true, valid: true }
  ]), null);
  assert.equal(resolveSettingsScopes([
    { scope: "system", present: true, valid: true },
    { scope: "system", present: true, valid: true }
  ]), null);
});

test("settings store persists validated documents and rejects malformed imports", () => {
  const storage = new MemoryStorage();
  const store = createSettingsCenterStore(storage);
  const document = createDefaultSettingsDocument();
  document.profiles.work["power.profile"] = "performance";
  assert.equal(store.save(document), true);
  assert.equal(store.load().profiles.work["power.profile"], "performance");
  assert.equal(storage.getItem(SETTINGS_STORAGE_KEY) !== null, true);

  const imported = store.importDocument(JSON.stringify(document));
  assert.equal(imported.profiles.work["power.profile"], "performance");
  assert.throws(() => store.importDocument("{broken"), /JSON/u);
  assert.throws(() => store.importDocument(JSON.stringify({ schema: "old" })), /проверку/u);
  assert.throws(() => store.importDocument("x".repeat(SETTINGS_MAX_BYTES + 1)), /256 KiB/u);
});

test("invalid values and unknown settings fail schema validation rather than being accepted", () => {
  const document = createDefaultSettingsDocument();
  document.profiles.work["power.profile"] = "overclock";
  assert.equal(validateSettingsDocument(document), false);

  const unknown = createDefaultSettingsDocument();
  unknown.profiles.work.unknownSetting = true;
  assert.equal(validateSettingsDocument(unknown), false);

  const normalized = normalizeSettingsDocument({ schema: "wrong", version: 100, profiles: {} });
  assert.equal(validateSettingsDocument(normalized), true);
});
