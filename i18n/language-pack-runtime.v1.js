export function validateLanguagePack(pack, sourceCatalogs) {
  if (!pack || typeof pack !== "object" || Array.isArray(pack)) {
    throw new Error("The language pack must contain a JSON object.");
  }
  const allowedProperties = new Set([
    "schema", "locale", "name", "direction", "reviewStatus", "coverage", "messages"
  ]);
  for (const key of Object.keys(pack)) {
    if (!allowedProperties.has(key)) throw new Error("Unknown language pack property: " + key);
  }
  if (pack.schema !== "duck.language-pack/v1") throw new Error("Unsupported language pack schema.");
  if (typeof pack.locale !== "string") throw new Error("The language tag is missing.");

  let locale;
  try {
    locale = Intl.getCanonicalLocales(pack.locale)[0];
  } catch {
    throw new Error("The language tag is not valid BCP-47.");
  }
  if (locale.length > 63) throw new Error("The language tag exceeds the 63-character pack limit.");
  if (locale !== pack.locale) throw new Error("Use the canonical BCP-47 tag: " + locale);
  if (locale === "en") throw new Error("The English source catalog cannot be replaced by an imported pack.");
  if (!["ltr", "rtl"].includes(pack.direction)) throw new Error("Text direction must be ltr or rtl.");
  if (typeof pack.name !== "string" || !pack.name.trim() || pack.name.length > 100) {
    throw new Error("A language display name (up to 100 characters) is required.");
  }
  if (pack.reviewStatus !== "human-reviewed") {
    throw new Error("The pack must declare reviewStatus: human-reviewed and be confirmed by the user.");
  }
  if (!["partial", "complete"].includes(pack.coverage)) {
    throw new Error("Coverage must be partial or complete.");
  }
  if (!pack.messages || typeof pack.messages !== "object" || Array.isArray(pack.messages)) {
    throw new Error("The messages section is missing.");
  }
  if (!sourceCatalogs || typeof sourceCatalogs !== "object") {
    throw new Error("Source catalogs are not available.");
  }

  const messageSurfaces = Object.keys(pack.messages);
  if (!Object.hasOwn(pack.messages, "common") || !Object.hasOwn(pack.messages, "mora") ||
      messageSurfaces.some((key) => key !== "common" && key !== "mora")) {
    throw new Error("Language packs must contain only the common and mora message surfaces.");
  }
  const sourceCommon = sourceCatalogs.common || {};
  const sourceMora = sourceCatalogs.mora || {};
  const common = pack.messages.common;
  const mora = pack.messages.mora;
  if (typeof common !== "object" || common === null || Array.isArray(common) ||
      typeof mora !== "object" || mora === null || Array.isArray(mora)) {
    throw new Error("Common and Mora message catalogs must be JSON objects.");
  }

  const validateMessages = (messages, source, surface) => {
    for (const [key, value] of Object.entries(messages)) {
      if (!Object.hasOwn(source, key)) throw new Error("Unknown " + surface + " message id: " + key);
      if (typeof value !== "string" || !value.trim() || value.includes("\uFFFD")) {
        throw new Error("Invalid or empty translation: " + surface + ":" + key);
      }
    }
  };
  validateMessages(common, sourceCommon, "common");
  validateMessages(mora, sourceMora, "mora");

  if (Object.keys(common).length + Object.keys(mora).length === 0) {
    throw new Error("The language pack contains no translated messages.");
  }
  if (pack.coverage === "complete") {
    const commonComplete = Object.keys(sourceCommon).every((key) => Object.hasOwn(common, key));
    const moraComplete = Object.keys(sourceMora).every((key) => Object.hasOwn(mora, key));
    if (!commonComplete || !moraComplete) {
      throw new Error("A complete pack must translate every common and Mora source message.");
    }
  }

  return {
    schema: pack.schema,
    locale,
    name: pack.name.trim(),
    direction: pack.direction,
    reviewStatus: "human-reviewed",
    coverage: pack.coverage,
    messages: {
      common: { ...common },
      mora: { ...mora }
    }
  };
}
