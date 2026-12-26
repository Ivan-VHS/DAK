import test from "node:test";
import assert from "node:assert/strict";
import { readFile } from "node:fs/promises";
import {
  normalizeLocaleTag,
  localeFallbackChain,
  resolveLocaleMessages,
  resolveLocaleDirection
} from "../i18n/locale-runtime.v1.js";

const registry = JSON.parse(await readFile(new URL("../i18n/languages.v1.json", import.meta.url), "utf8"));
const catalogSet = JSON.parse(await readFile(new URL("../i18n/catalogs.v1.json", import.meta.url), "utf8"));
const moraCatalogSet = JSON.parse(await readFile(new URL("../i18n/mora.v1.json", import.meta.url), "utf8"));
const nativeCatalog = JSON.parse(await readFile(new URL("../i18n/native-mora.v1.json", import.meta.url), "utf8"));
const moraSource = await readFile(new URL("../mora/native/main.cpp", import.meta.url), "utf8");
const moraApps = JSON.parse(await readFile(new URL("../mora/apps.json", import.meta.url), "utf8"));
const nativeLocaleHeader = await readFile(new URL("../include/dak/i18n/locale.h", import.meta.url), "utf8");
const cmakeSource = await readFile(new URL("../CMakeLists.txt", import.meta.url), "utf8");

test("registry contains 350 unique, valid BCP-47 language tags", () => {
  assert.equal(registry.count, 350);
  assert.equal(registry.languages.length, 350);
  assert.equal(new Set(registry.languages).size, 350);
  for (const tag of registry.languages) assert.equal(Intl.getCanonicalLocales(tag)[0], tag);
});

test("translation coverage is reported separately from registered languages", () => {
  assert.equal(registry.coverage.completeTranslation, false);
  assert.equal(registry.coverage.translatedLocaleCount, 5);
  assert.equal(registry.translationLocales.length, 5);
  assert.ok(registry.languages.length > registry.translationLocales.length);
});

test("legacy Mora locale values normalize to the catalog identifiers", () => {
  assert.equal(normalizeLocaleTag("ru-RU", registry.languages), "ru");
  assert.equal(normalizeLocaleTag("zh-CN", registry.languages), "zh-Hans");
  assert.equal(normalizeLocaleTag("zh-cn", registry.languages), "zh-Hans");
  assert.equal(normalizeLocaleTag("zh-Hans-CN", registry.languages), "zh-Hans");
  assert.equal(normalizeLocaleTag("uk-UA", registry.languages), "uk");
  assert.equal(normalizeLocaleTag("fr-CA", registry.languages), "fr");
});

test("invalid or unregistered tags are rejected", () => {
  assert.equal(normalizeLocaleTag("not_a_locale", registry.languages), null);
  assert.equal(normalizeLocaleTag("zz-ZZ", registry.languages), null);
  assert.equal(normalizeLocaleTag("zz-ZZ", registry.languages, true), "zz-ZZ");
  assert.equal(normalizeLocaleTag("", registry.languages), null);
});

test("fallback chain prefers exact tag, then parents, then source", () => {
  assert.deepEqual(localeFallbackChain("zh-Hans-CN"), ["zh-Hans-CN", "zh-Hans", "zh", "en"]);
  assert.deepEqual(localeFallbackChain("en"), ["en"]);
});


test("private-use-only locale tags do not produce invalid parent candidates", () => {
  assert.deepEqual(localeFallbackChain("x-project"), ["x-project", "en"]);
});

test("message resolution overlays the requested locale on source messages", () => {
  const messages = resolveLocaleMessages(catalogSet.locales, "uk", "en");
  assert.equal(messages["common.action.cancel"], "Скасувати");
  assert.equal(messages["common.action.close"], "Закрити");
  const fallback = resolveLocaleMessages(catalogSet.locales, "fr", "en");
  assert.equal(fallback["common.action.cancel"], "Cancel");
});

test("direction metadata handles RTL and defaults to LTR", () => {
  assert.equal(resolveLocaleDirection(registry, "ar", catalogSet.locales), "rtl");
  assert.equal(resolveLocaleDirection(registry, "fa", catalogSet.locales), "rtl");
  assert.equal(resolveLocaleDirection(registry, "en", catalogSet.locales), "ltr");
});

test("native Mora has a reviewed-key surface catalog without false completeness", () => {
  assert.equal(nativeCatalog.schema, "duck.native-mora-catalog/v1");
  const sourceKeys = Object.keys(nativeCatalog.locales.en.messages).sort();
  assert.equal(sourceKeys.length, 118);
  for (const [tag, bundle] of Object.entries(nativeCatalog.locales)) {
    assert.equal(registry.languages.includes(tag), true);
    assert.equal(bundle.status, "partial");
    assert.deepEqual(Object.keys(bundle.messages).sort(), sourceKeys);
  }
  assert.equal(registry.nativeTranslationLocales.length, 5);
});

test("native Mora exposes the shared 350-locale service and Qt selector", () => {
  assert.match(moraSource, /dak_i18n_translate/);
  assert.match(moraSource, /dak_i18n_locale_direction/);
  assert.match(moraSource, /native-locale-selector/);
  assert.match(moraSource, /DAK_I18N_LOCALE_TAG_MAX/);
  assert.match(nativeLocaleHeader, /dak_i18n_locale_fallback_chain/);
  assert.match(cmakeSource, /add_library\(dak_i18n_locale STATIC/);
  assert.match(cmakeSource, /dak-i18n-locale-contract/);
});

test("locale fallback drops a Unicode extension as a unit", () => {
  assert.deepEqual(localeFallbackChain("en-US-u-ca-gregory"), ["en-US-u-ca-gregory", "en-US", "en"]);
});

test("web Mora catalog keys are complete for the five bundled locale packs", () => {
  assert.equal(moraCatalogSet.schema, "duck.mora-catalog/v1");
  const keys = Object.keys(moraCatalogSet.locales.en.messages).sort();
  assert.equal(keys.length, 45);
  for (const [tag, bundle] of Object.entries(moraCatalogSet.locales)) {
    assert.equal(registry.languages.includes(tag), true);
    assert.deepEqual(Object.keys(bundle.messages).sort(), keys);
    assert.equal(bundle.status, tag === "en" ? "source" : "complete");
  }
});

test("native Mora application windows use stable translated message IDs", () => {
  const requiredIds = [
    "app.poi.placeholder",
    "app.poi.savedSettings",
    "app.poi.save",
    "app.files.description",
    "app.files.name",
    "app.files.chooseFolder",
    "app.audio.sessionTitle",
    "app.audio.unavailable",
    "app.workbench.reaper",
    "app.workbench.pytyliki",
    "app.workbench.oplague",
    "app.workbench.ventusample",
    "app.catalog.notConnected",
    "home.tile.files",
    "home.tile.notes",
    "home.tile.language",
    "home.tile.audio",
    "workspace.technicalBoundary",
    "workspace.localeInvalid"
  ];
  for (const [locale, bundle] of Object.entries(nativeCatalog.locales)) {
    for (const key of requiredIds) {
      assert.equal(typeof bundle.messages[key], "string", locale + " is missing " + key);
    }
  }
  assert.match(moraSource, /void setLocale\(const QJsonObject& localeCatalogs, const QString& localeTag\)/);
  assert.match(moraSource, /it.value\(\)->setText\(nativeText/);
});

test("native application categories have translated labels in every core locale", () => {
  const apps = [
    ...(moraApps.built_in_apps || []),
    ...(moraApps.ecosystem_workbenches || [])
  ];
  const categories = [...new Set(apps.map((app) => app.category).filter(Boolean))];
  assert.ok(categories.length > 0);
  for (const [locale, bundle] of Object.entries(nativeCatalog.locales)) {
    for (const category of categories) {
      assert.equal(
        typeof bundle.messages["category." + category],
        "string",
        locale + " is missing native category translation for " + category
      );
    }
  }
});
