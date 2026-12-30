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

test("folder and mouse controls are present in the 13-domain settings catalog", () => {
  const catalog = getSettingsCatalog();
  const byId = new Map(catalog.map((item) => [item.id, item]));
  const required = [
    "storage.folderView", "storage.folderSort", "storage.folderSortDirection", "storage.showHiddenFiles",
    "input.pointerSpeed", "input.pointerAcceleration", "input.mousePrimaryButton",
    "input.scrollSpeed", "input.doubleClickInterval", "input.pointerSize", "input.pointerTheme", "input.naturalScroll"
  ];
  for (const id of required) assert.ok(byId.has(id), id + " must be configurable");
  assert.equal(byId.get("storage.folderView").default, "Подробности");
  assert.equal(byId.get("storage.showHiddenFiles").default, false);
  assert.equal(byId.get("input.pointerSpeed").default, 10);
  assert.equal(byId.get("input.pointerSize").default, 24);
  assert.equal(byId.get("input.pointerTheme").default, "Nexus");
  assert.equal(byId.get("input.pointerTheme").options.length, 16);
  assert.deepEqual(byId.get("input.pointerTheme").options.slice(0, 4), ["Nexus", "Noir", "VHS", "Dipset"]);
  assert.ok(searchSettings("скрытые файлы").some((item) => item.id === "storage.showHiddenFiles"));
  assert.ok(searchSettings("ускорение мыши").some((item) => item.id === "input.pointerAcceleration"));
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

test("network endpoints and time values are validated before persistence", () => {
  const invalidDns = createDefaultSettingsDocument();
  invalidDns.profiles.work["network.dnsPrimary"] = "999.1.1.1";
  assert.equal(validateSettingsDocument(invalidDns), false);

  const validDns = createDefaultSettingsDocument();
  validDns.profiles.work["network.dnsPrimary"] = "1.1.1.1";
  validDns.profiles.work["network.dnsSecondary"] = "2606:4700:4700::1111";
  validDns.profiles.work["network.doh"] = "https://dns.example/dns-query";
  validDns.profiles.work["applications.timezone"] = "Europe/Kyiv";
  assert.equal(validateSettingsDocument(validDns), true);

  const invalidDoh = createDefaultSettingsDocument();
  invalidDoh.profiles.work["network.doh"] = "http://resolver.example/dns-query";
  assert.equal(validateSettingsDocument(invalidDoh), false);

  const invalidSchedule = createDefaultSettingsDocument();
  invalidSchedule.profiles.work["applications.activeHours"] = "25:99–28:00";
  assert.equal(validateSettingsDocument(invalidSchedule), false);
});

test("workload profiles start with distinct, scenario-specific preference baselines", () => {
  const document = createDefaultSettingsDocument();
  assert.equal(document.profiles.audio["system.realtime"], true);
  assert.equal(document.profiles.games["power.thermal"], "Производительность");
  assert.equal(document.profiles.travel["power.profile"], "saver");
  assert.equal(document.profiles.development["system.logLevel"], "Отладка");
  assert.equal(document.profiles.presentation["personalization.focusMode"], true);
  assert.equal(document.profiles.work["power.profile"], "balanced");
});

test("native Mora portable profiles import into the browser catalog with enum migration", () => {
  const storage = new MemoryStorage();
  const store = createSettingsCenterStore(storage);
  const portable = {
    schema: "dak.settings-center.profile.v1",
    version: 1,
    profile: "audio",
    values: {
      "power.profile": "Максимальная производительность",
      "personalization.locale": "Русский",
      "personalization.density": "Компактная",
      "sound.sampleRate": "96000 Hz",
      "unknown.native.option": true
    }
  };
  const imported = store.importDocument(JSON.stringify(portable));
  assert.equal(imported.activeProfile, "audio");
  assert.equal(imported.profiles.audio["power.profile"], "performance");
  assert.equal(imported.profiles.audio["personalization.locale"], "ru-RU");
  assert.equal(imported.profiles.audio["personalization.density"], "compact");
  assert.equal(imported.profiles.audio["sound.sampleRate"], "96000 Hz");
  assert.equal(validateSettingsDocument(imported), true);
});
