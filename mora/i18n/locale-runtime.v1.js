const LEGACY_ALIASES = new Map([
  ["ru-RU", "ru"],
  ["uk-UA", "uk"],
  ["zh-CN", "zh-Hans"],
  ["zh-SG", "zh-Hans"],
  ["zh-CHS", "zh-Hans"]
]);

export function normalizeLocaleTag(input, supportedTags = [], allowUnlistedValidTag = false) {
  if (typeof input !== "string" || !input.trim()) return null;
  const requested = input.trim();
  let canonical;
  try {
    const normalized = Intl.getCanonicalLocales(requested)[0];
    canonical = Intl.getCanonicalLocales(LEGACY_ALIASES.get(normalized) || normalized)[0];
  } catch {
    return null;
  }
  const supported = new Set(supportedTags);
  const parts = canonical.split("-");
  while (parts.length) {
    const candidate = parts.join("-");
    if (supported.has(candidate)) return candidate;
    parts.pop();
  }
  return allowUnlistedValidTag ? canonical : null;
}

export function localeFallbackChain(locale, sourceLocale = "en") {
  if (typeof locale !== "string" || !locale) return [sourceLocale];
  const chain = [];
  let candidate = locale;
  while (candidate) {
    if (!chain.includes(candidate)) chain.push(candidate);
    const parts = candidate.split("-");
    if (parts[0].toLowerCase() === "x") {
      candidate = "";
      continue;
    }
    const extensionIndex = parts.findIndex((part, index) => index > 0 && part.length === 1);
    if (extensionIndex > 0) {
      candidate = parts.slice(0, extensionIndex).join("-");
    } else {
      const separator = candidate.lastIndexOf("-");
      candidate = separator > 0 ? candidate.slice(0, separator) : "";
    }
  }
  if (!chain.includes(sourceLocale)) chain.push(sourceLocale);
  return chain;
}

export function resolveLocaleMessages(locales, locale, sourceLocale = "en") {
  if (!locales || typeof locales !== "object") return {};
  const chain = localeFallbackChain(locale, sourceLocale).reverse();
  const messages = {};
  for (const tag of chain) {
    const entry = locales[tag];
    if (!entry || !entry.messages || typeof entry.messages !== "object") continue;
    Object.assign(messages, entry.messages);
  }
  return messages;
}

export function resolveLocaleDirection(registry, locale, locales = {}) {
  const explicit = locales?.[locale]?.direction;
  if (explicit === "rtl" || explicit === "ltr") return explicit;
  const language = String(locale || "").split("-")[0];
  return Array.isArray(registry?.rtlLanguages) && registry.rtlLanguages.includes(language)
    ? "rtl"
    : "ltr";
}
