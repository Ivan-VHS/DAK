import {
  normalizeLocaleTag,
  resolveLocaleMessages
} from "../i18n/locale-runtime.v1.js";

const SUPPORTED_LOCALES = ["en", "ru", "uk", "zh-Hans", "ar"];
const LEGACY_TEXT = {
  "Рабочий стол": {
    en: "Desktop",
    ru: "Рабочий стол",
    uk: "Робочий стіл",
    "zh-Hans": "桌面",
    ar: "سطح المكتب"
  },
  "Desktop": {
    en: "Desktop",
    ru: "Рабочий стол",
    uk: "Робочий стіл",
    "zh-Hans": "桌面",
    ar: "سطح المكتب"
  },
  "Настройки": {
    en: "Settings",
    ru: "Настройки",
    uk: "Налаштування",
    "zh-Hans": "设置",
    ar: "الإعدادات"
  },
  "Settings": {
    en: "Settings",
    ru: "Настройки",
    uk: "Налаштування",
    "zh-Hans": "设置",
    ar: "الإعدادات"
  }
};

export function detectLocale(savedLocale, browserLocale) {
  const saved = normalizeLocaleTag(savedLocale, SUPPORTED_LOCALES);
  if (saved) return saved;

  const browser = normalizeLocaleTag(browserLocale, SUPPORTED_LOCALES);
  if (browser) return browser;

  return "ru";
}

export function translateText(text, locale = "ru") {
  if (typeof text !== "string") return text;
  const normalized = normalizeLocaleTag(locale, SUPPORTED_LOCALES) || "ru";
  const entry = LEGACY_TEXT[text];
  return entry?.[normalized] ?? text;
}

export function formatItemCount(count, locale = "en") {
  const safeCount = Number.isFinite(count) ? Math.max(0, Math.trunc(count)) : 0;
  const normalized = normalizeLocaleTag(locale, SUPPORTED_LOCALES) || "en";

  if (normalized === "ru" || normalized === "uk") {
    const mod10 = safeCount % 10;
    const mod100 = safeCount % 100;
    const one = normalized === "ru" ? "элемент" : "елемент";
    const few = normalized === "ru" ? "элемента" : "елементи";
    const many = normalized === "ru" ? "элементов" : "елементів";
    const suffix = mod10 === 1 && mod100 !== 11
      ? one
      : mod10 >= 2 && mod10 <= 4 && (mod100 < 12 || mod100 > 14)
        ? few
        : many;
    return safeCount + " " + suffix;
  }

  const category = new Intl.PluralRules(normalized).select(safeCount);
  if (normalized === "zh-Hans") return safeCount + " 个项目";
  if (normalized === "ar") {
    return new Intl.NumberFormat(normalized).format(safeCount) + " " +
      (category === "one" ? "عنصر" : category === "two" ? "عنصران" : "عناصر");
  }
  return safeCount + (category === "one" ? " item" : " items");
}

export function resolveSurfaceMessages(catalogs, locale, sourceLocale = "en") {
  return resolveLocaleMessages(catalogs, locale, sourceLocale);
}
