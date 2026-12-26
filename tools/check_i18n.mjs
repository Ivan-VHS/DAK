#!/usr/bin/env node
import { readFile } from "node:fs/promises";
import { resolve } from "node:path";
import { fileURLToPath } from "node:url";

const root = resolve(fileURLToPath(new URL("..", import.meta.url)));
const fail = (message) => { console.error(`i18n: ${message}`); process.exitCode = 1; };
const readJson = async (path) => JSON.parse(await readFile(resolve(root, path), "utf8"));
const isRecord = (value) => value !== null && typeof value === "object" && !Array.isArray(value);

try {
  const manifest = await readJson("i18n/manifest.v1.json");
  const set = await readJson("i18n/catalogs.v1.json");
  const moraSet = await readJson("i18n/mora.v1.json");
  const registry = await readJson("i18n/languages.v1.json");
  const nativeCatalog = await readJson("i18n/native-mora.v1.json");
  const packSchema = await readJson("i18n/language-pack.v1.schema.json");

  if (manifest.schema !== "duck.i18n-manifest/v1") fail("unsupported manifest schema");
  if (set.schema !== "duck.i18n-catalog-set/v1") fail("unsupported catalog-set schema");
  if (manifest.sourceLocale !== set.sourceLocale) fail("source locale differs between manifest and catalog set");
  if (moraSet.schema !== "duck.mora-catalog/v1" ||
      moraSet.sourceLocale !== manifest.sourceLocale) {
    fail("Mora catalog schema or source locale is invalid");
  }
  const moraSource = moraSet.locales?.[manifest.sourceLocale];
  if (!isRecord(moraSource?.messages)) fail("Mora source catalog has no messages object");
  const moraKeys = Object.keys(moraSource?.messages ?? {}).sort();
  if (moraKeys.length === 0) fail("Mora source catalog is empty");
  for (const [tag, bundle] of Object.entries(moraSet.locales ?? {})) {
    try {
      if (Intl.getCanonicalLocales(tag)[0] !== tag) fail(`Mora catalog tag is not canonical: ${tag}`);
    } catch {
      fail(`Mora catalog tag is invalid: ${tag}`);
    }
    if (!isRecord(bundle?.messages)) { fail(`Mora messages missing for ${tag}`); continue; }
    for (const key of Object.keys(bundle.messages)) {
      if (!Object.hasOwn(moraSource.messages, key)) fail(`Unknown Mora message id: ${tag}:${key}`);
      if (typeof bundle.messages[key] !== "string" || !bundle.messages[key].trim()) {
        fail(`Empty Mora translation: ${tag}:${key}`);
      }
      if (bundle.messages[key].includes("\uFFFD")) fail(`Replacement character in Mora: ${tag}:${key}`);
    }
    if (bundle.status === "complete") {
      const missing = moraKeys.filter((key) => !Object.hasOwn(bundle.messages, key));
      const extra = Object.keys(bundle.messages).filter((key) => !Object.hasOwn(moraSource.messages, key));
      if (missing.length || extra.length) {
        fail(`Mora ${tag} is marked complete but key coverage differs (missing: ${missing.join(", ") || "none"}; extra: ${extra.join(", ") || "none"})`);
      }
    }
    if (tag === manifest.sourceLocale && bundle.status !== "source") {
      fail("Mora source locale must have status=source");
    }
  }
  const moraCatalogTags = Object.keys(moraSet.locales ?? {}).sort();
  if (JSON.stringify(moraCatalogTags) !== JSON.stringify(Object.keys(manifest.catalogs ?? {}).sort())) {
    fail("Mora catalog locale set differs from the registered core catalog set");
  }

  if (!manifest.languageTags?.acceptAnyWellFormedTag) fail("manifest must accept any well-formed BCP-47 tag");
  if (!Array.isArray(manifest.fallback) || manifest.fallback.at(-1) !== manifest.sourceLocale) {
    fail("fallback chain must end at the source locale");
  }

  const canonical = (tag) => {
    if (typeof tag !== "string" || !tag.trim()) throw new Error("empty locale tag");
    return Intl.getCanonicalLocales(tag)[0];
  };
  if (registry.schema !== "duck.language-registry/v1") fail("unsupported language registry schema");
  if (registry.product !== "Duck" || registry.standard !== "BCP-47") fail("language registry product or tag standard is invalid");
  if (!Array.isArray(registry.languages) || registry.languages.length !== 350) fail("language registry must contain exactly 350 tags");
  if (new Set(registry.languages ?? []).size !== 350) fail("language registry contains duplicate tags");
  if (registry.count !== 350) fail("language registry count metadata must be 350");
  for (const tag of registry.languages ?? []) {
    try {
      if (canonical(tag) !== tag) fail(`language registry tag is not canonical: ${tag}`);
    } catch {
      fail(`invalid language registry tag: ${tag}`);
    }
  }
  const registryCatalogs = [...(registry.translationLocales ?? [])].sort();
  const manifestCatalogs = Object.keys(manifest.catalogs ?? {}).sort();
  if (JSON.stringify(registryCatalogs) !== JSON.stringify(manifestCatalogs)) {
    fail("registry translationLocales must match the actual manifest catalog set");
  }
  if (manifest.languageRegistry?.file !== "languages.v1.json" || manifest.languageRegistry?.count !== 350) {
    fail("manifest languageRegistry metadata is missing or inconsistent");
  }
  for (const tag of registry.rtlLanguages ?? []) {
    if (!registry.languages.includes(tag)) fail(`RTL language is not registered: ${tag}`);
  }
  if (registry.coverage?.completeTranslation !== false ||
      registry.coverage?.translatedLocaleCount !== manifestCatalogs.length) {
    fail("registry must distinguish available catalogs from complete OS translation");
  }

  if (packSchema.title !== "Duck offline language pack v1" ||
      packSchema.properties?.schema?.const !== "duck.language-pack/v1" ||
      packSchema.properties?.reviewStatus?.const !== "human-reviewed" ||
      packSchema.properties?.coverage?.enum?.join(",") !== "partial,complete") {
    fail("offline language pack JSON schema is missing required review and coverage constraints");
  }

  if (nativeCatalog.schema !== "duck.native-mora-catalog/v1" ||
      nativeCatalog.sourceLocale !== manifest.sourceLocale) {
    fail("native Mora catalog schema or source locale is invalid");
  }
  const nativeSource = nativeCatalog.locales?.[manifest.sourceLocale];
  if (!isRecord(nativeSource?.messages) || Object.keys(nativeSource.messages).length === 0) {
    fail("native Mora source catalog is empty");
  }
  const nativeKeys = Object.keys(nativeSource?.messages ?? {}).sort();
  for (const [tag, bundle] of Object.entries(nativeCatalog.locales ?? {})) {
    try {
      if (canonical(tag) !== tag) fail(`native Mora locale tag is not canonical: ${tag}`);
    } catch {
      fail(`native Mora locale tag is invalid: ${tag}`);
    }
    if (!registry.languages.includes(tag)) fail(`native Mora locale is not registered: ${tag}`);
    if (!isRecord(bundle.messages)) { fail(`native Mora messages missing for ${tag}`); continue; }
    for (const key of Object.keys(bundle.messages)) {
      if (!nativeKeys.includes(key)) fail(`native Mora has unknown message id: ${tag}:${key}`);
      if (typeof bundle.messages[key] !== "string" || !bundle.messages[key].trim()) {
        fail(`native Mora has empty message: ${tag}:${key}`);
      }
      if (bundle.messages[key].includes("\uFFFD")) fail(`replacement character in native Mora: ${tag}:${key}`);
    }
    if (bundle.status === "complete") {
      const missing = nativeKeys.filter((key) => !Object.hasOwn(bundle.messages, key));
      if (missing.length) fail(`native Mora ${tag} is marked complete but misses: ${missing.join(", ")}`);
    }
  }
  const nativeLocaleTags = Object.keys(nativeCatalog.locales ?? {}).sort();
  const manifestNativeTags = [...(manifest.nativeCatalog?.locales ?? [])].sort();
  const registryNativeTags = [...(registry.nativeTranslationLocales ?? [])].sort();
  if (JSON.stringify(nativeLocaleTags) !== JSON.stringify(manifestNativeTags) ||
      JSON.stringify(nativeLocaleTags) !== JSON.stringify(registryNativeTags)) {
    fail("native Mora locale catalogs differ from manifest/registry metadata");
  }
  if (manifest.nativeCatalog?.file !== "native-mora.v1.json" ||
      manifest.nativeCatalog?.completeTranslation !== false) {
    fail("native Mora partial-coverage metadata is missing");
  }


  const source = set.locales?.[manifest.sourceLocale];
  if (!isRecord(source?.messages)) fail("source catalog has no messages object");
  const sourceKeys = Object.keys(source?.messages ?? {}).sort();
  if (sourceKeys.length === 0) fail("source catalog is empty");

  for (const [tag, entry] of Object.entries(manifest.catalogs ?? {})) {
    let canonicalTag;
    try { canonicalTag = canonical(tag); }
    catch { fail(`invalid BCP-47 tag: ${tag}`); continue; }
    if (canonicalTag !== tag) fail(`locale tag is not canonical: ${tag}; use ${canonicalTag}`);
    if (!isRecord(entry)) { fail(`manifest entry for ${tag} is invalid`); continue; }

    const bundle = set.locales?.[tag];
    if (!isRecord(bundle)) { fail(`catalog is missing for ${tag}`); continue; }
    if (bundle.name?.trim() === "" || !["ltr", "rtl"].includes(bundle.direction)) {
      fail(`catalog metadata is invalid for ${tag}`);
    }
    if (!isRecord(bundle.messages)) { fail(`messages object is missing for ${tag}`); continue; }

    const keys = Object.keys(bundle.messages).sort();
    for (const key of keys) {
      if (typeof bundle.messages[key] !== "string" || bundle.messages[key].trim() === "") {
        fail(`empty or non-string message: ${tag}:${key}`);
      }
      if (bundle.messages[key].includes("\uFFFD")) fail(`replacement character in ${tag}:${key}`);
    }
    if (entry.status === "complete") {
      const missing = sourceKeys.filter((key) => !Object.hasOwn(bundle.messages, key));
      const extra = keys.filter((key) => !Object.hasOwn(source.messages, key));
      if (missing.length || extra.length) fail(`${tag} is marked complete but key coverage differs (missing: ${missing.join(", ") || "none"}; extra: ${extra.join(", ") || "none"})`);
    }
    if (tag === manifest.sourceLocale && entry.status !== "source") fail("source locale must have status=source");
  }

  for (const tag of Object.keys(set.locales ?? {})) {
    try { canonical(tag); } catch { fail(`catalog set contains invalid locale tag: ${tag}`); }
    if (!Object.hasOwn(manifest.catalogs ?? {}, tag)) fail(`catalog ${tag} is not registered in manifest`);
  }

  if (typeof Intl.Segmenter !== "function") fail("runtime lacks Intl.Segmenter; grapheme-aware text editing cannot be verified");
  for (const tag of Object.keys(manifest.catalogs ?? {})) {
    try {
      new Intl.NumberFormat(tag).format(12345.67);
      new Intl.DateTimeFormat(tag).format(new Date("2026-01-02T03:04:05Z"));
      new Intl.PluralRules(tag).select(2);
    } catch (error) {
      fail(`Intl locale services failed for ${tag}: ${error.message}`);
    }
  }

  if (process.exitCode) process.exit(process.exitCode);
  console.log(`i18n: ${manifest.project} passed; ${registry.languages.length} registered BCP-47 tags, ${Object.keys(manifest.catalogs).length} core catalogs, ${moraKeys.length} web Mora messages, ${Object.keys(nativeSource.messages).length} native Mora messages; full OS translation remains separately tracked.`);
} catch (error) {
  fail(error.stack ?? String(error));
}
