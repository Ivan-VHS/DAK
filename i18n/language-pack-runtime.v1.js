const PLACEHOLDER = /\\{([A-Za-z][A-Za-z0-9_]*)\\}/g;

function isRecord(value) {
  return value !== null && typeof value === "object" && !Array.isArray(value);
}

function placeholders(value) {
  return [...String(value).matchAll(PLACEHOLDER)].map(match => match[1]).sort();
}

function assertMessageCatalog(messages, source, surface) {
  if (!isRecord(messages)) throw new Error(`The ${surface} catalog must be an object.`);
  for (const [id, value] of Object.entries(messages)) {
    if (!Object.hasOwn(source, id)) throw new Error(`Unknown ${surface} message ID: ${id}`);
    if (typeof value !== "string" || !value.trim() || value.includes("\\uFFFD")) {
      throw new Error(`Empty or invalid ${surface} translation: ${id}`);
    }
    if (value.normalize("NFC") !== value) throw new Error(`Non-NFC translation: ${surface}:${id}`);
    if (JSON.stringify(placeholders(source[id])) !== JSON.stringify(placeholders(value))) {
      throw new Error(`Placeholder mismatch: ${surface}:${id}`);
    }
  }
}

export function validateLanguagePack(pack, sourceCatalogs) {
  if (!isRecord(pack)) throw new Error("The language pack must be a JSON object.");
  const allowed = new Set(["schema", "locale", "name", "direction", "reviewStatus", "coverage", "messages"]);
  for (const key of Object.keys(pack)) {
    if (!allowed.has(key)) throw new Error(`Unknown language pack property: ${key}`);
  }
  if (pack.schema !== "duck.language-pack/v1") throw new Error("Unsupported language pack schema.");
  if (typeof pack.locale !== "string") throw new Error("The language tag is missing.");

  let locale;
  try { locale = Intl.getCanonicalLocales(pack.locale)[0]; }
  catch { throw new Error("The language tag is not valid BCP-47."); }
  if (locale.length > 63) throw new Error("The language tag exceeds the 63-character pack limit.");
  if (locale !== pack.locale) throw new Error(`Use the canonical BCP-47 tag: ${locale}`);
  if (locale === "en") throw new Error("The English source catalog cannot be replaced by an imported pack.");
  if (!["ltr", "rtl"].includes(pack.direction)) throw new Error("Text direction must be ltr or rtl.");
  if (typeof pack.name !== "string" || !pack.name.trim() || pack.name.length > 100) {
    throw new Error("A language display name (up to 100 characters) is required.");
  }
  if (pack.reviewStatus !== "human-reviewed") {
    throw new Error("The pack must declare reviewStatus: human-reviewed and be confirmed by the user.");
  }
  if (!["partial", "complete"].includes(pack.coverage)) throw new Error("Coverage must be partial or complete.");
  if (!isRecord(pack.messages)) throw new Error("The messages section is missing.");
  if (!isRecord(sourceCatalogs)) throw new Error("Source catalogs are not available.");

  const surfaces = Object.keys(pack.messages);
  if (!Object.hasOwn(pack.messages, "common") || !Object.hasOwn(pack.messages, "mora") ||
      surfaces.some(key => key !== "common" && key !== "mora")) {
    throw new Error("Language packs must contain only the common and mora message surfaces.");
  }
  const sourceCommon = sourceCatalogs.common;
  const sourceMora = sourceCatalogs.mora;
  assertMessageCatalog(pack.messages.common, sourceCommon, "common");
  assertMessageCatalog(pack.messages.mora, sourceMora, "mora");
  if (Object.keys(pack.messages.common).length + Object.keys(pack.messages.mora).length === 0) {
    throw new Error("The language pack contains no translated messages.");
  }
  if (pack.coverage === "complete") {
    const commonComplete = Object.keys(sourceCommon).every(key => Object.hasOwn(pack.messages.common, key));
    const moraComplete = Object.keys(sourceMora).every(key => Object.hasOwn(pack.messages.mora, key));
    if (!commonComplete || !moraComplete) {
      throw new Error("A complete pack must translate every common and Mora source message.");
    }
  }
  return Object.freeze({
    schema: pack.schema,
    locale,
    name: pack.name.trim(),
    direction: pack.direction,
    reviewStatus: "human-reviewed",
    coverage: pack.coverage,
    messages: {
      common: { ...pack.messages.common },
      mora: { ...pack.messages.mora }
    }
  });
}
