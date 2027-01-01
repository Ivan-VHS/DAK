const LEGACY_ALIASES = new Map([
  ["ru-RU", "ru"],
  ["uk-UA", "uk"],
  ["zh-CN", "zh-Hans"],
  ["zh-SG", "zh-Hans"],
  ["zh-CHS", "zh-Hans"],
  ["zh-Hant-CN", "zh-Hant"]
]);

export function normalizeLocaleTag(input, supportedTags = [], allowUnlistedValidTag = false) {
  if (typeof input !== "string" || !input.trim()) return null;
  let canonical;
  try {
    const raw = input.trim();
    const candidate = LEGACY_ALIASES.get(raw) || raw;
    canonical = Intl.getCanonicalLocales(candidate)[0];
  } catch {
    return null;
  }

  const supported = new Set(supportedTags);
  const chain = localeFallbackChain(canonical, "");
  for (const candidate of chain) {
    if (supported.has(candidate)) return candidate;
  }
  return allowUnlistedValidTag ? canonical : null;
}

export function localeFallbackChain(locale, sourceLocale = "en") {
  if (typeof locale !== "string" || !locale) return sourceLocale ? [sourceLocale] : [];
  const chain = [];
  let candidate = locale;
  while (candidate && !chain.includes(candidate)) {
    chain.push(candidate);
    const parts = candidate.split("-");
    const extensionIndex = parts.findIndex((part, index) => index > 0 && part.length === 1);
    const base = extensionIndex > 0 ? parts.slice(0, extensionIndex) : parts;
    if (base[0]?.toLowerCase() === "x") break;
    if (base.length > 1) base.pop();
    else break;
    candidate = base.join("-");
  }
  if (sourceLocale && !chain.includes(sourceLocale)) chain.push(sourceLocale);
  return chain;
}

export function resolveLocaleMessages(locales, locale, sourceLocale = "en") {
  if (!locales || typeof locales !== "object") return {};
  const result = {};
  for (const tag of localeFallbackChain(locale, sourceLocale).reverse()) {
    const messages = locales[tag]?.messages;
    if (messages && typeof messages === "object") Object.assign(result, messages);
  }
  return result;
}

export function resolveLocaleDirection(registry, locale, locales = {}) {
  const explicit = locales?.[locale]?.direction;
  if (explicit === "rtl" || explicit === "ltr") return explicit;
  const language = String(locale || "").split("-")[0].toLowerCase();
  return Array.isArray(registry?.rtlLanguages) && registry.rtlLanguages.includes(language)
    ? "rtl"
    : "ltr";
}
