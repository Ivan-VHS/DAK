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
