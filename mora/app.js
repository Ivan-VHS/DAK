import { MORA_COMMONS_APPS, MORA_COMMONS_CATEGORIES, filterCommonsApps } from "./commons-catalog.js";
import { mediaStudioPanelMarkup, initMediaStudioPanel } from "./media-studio.js";
import { readLocalDocument, writeLocalDocument } from "./local-store.js";
import {filterDuckSystemTools,summarizeDuckSystemTools,duckSystemToolEvidence,duckSystemToolMaturityLabel} from "./system-tools.js";
import { initializeSystemAtlasPanel } from "./system-atlas.js";

import {
  RECOVERY_KEY,
  buildIntentPlan,
  createRecoverySnapshot,
  hashFile,
  inspectExecutable,
  loadPreferences,
  normalizePreferences,
  savePreferences,
  validateRecoverySnapshot
} from "./core.js";

const DAK_ACCENT = "#FFD700";
const CURSOR_THEMES = Object.freeze([
  ["mono-signal","Моно-сигнал"],["citrus-pulse","Цитрус-пульс"],["carbon-glass","Карбоновое стекло"],
  ["neon-circuit","Неон-схема"],["vapor-wave","Вейв"],["frostline","Ледяная линия"],
  ["solar-edge","Солнечный край"],["chrome-dot","Хромовая точка"],["pixel-pilot","Пиксельный пилот"],
  ["soft-outline","Мягкий контур"],["orbit","Орбита"],["kinetic-dash","Кинетический штрих"],
  ["paper-ink","Бумага и тушь"],["cyber-lime","Кибер-лайм"],["scarlet-vector","Алый вектор"],
  ["deep-violet","Глубокий фиолет"],["aqua-motion","Аква-движение"],["amber-core","Янтарное ядро"],
  ["minimal-ghost","Минимал-призрак"],["aurora-grid","Полярная сетка"]
]);
const CURSOR_THEME_COLORS = Object.freeze({
  "mono-signal":"#FFD400","citrus-pulse":"#C8F500","carbon-glass":"#F4F7FA","neon-circuit":"#00E5FF",
  "vapor-wave":"#FF72C6","frostline":"#9DEBFF","solar-edge":"#FFB000","chrome-dot":"#BFC7D1",
  "pixel-pilot":"#F7E733","soft-outline":"#F2F2F2","orbit":"#8B9CFF","kinetic-dash":"#FF4D6D",
  "paper-ink":"#E9DCC3","cyber-lime":"#B6FF3B","scarlet-vector":"#FF445E","deep-violet":"#B58CFF",
  "aqua-motion":"#41E6CF","amber-core":"#FFBF47","minimal-ghost":"#D8DDE4","aurora-grid":"#73F0C7"
});

const appDefinitions = {
  "dak-system": { name: "DAK System", subtitle: "Единый центр управления ОС", color: DAK_ACCENT, glyph: "D" },
  cockos: { name: "Cockos", subtitle: "Звук и запись", color: DAK_ACCENT, glyph: "∿" },
  kavun: { name: "Kavun", subtitle: "Фотографии", color: DAK_ACCENT, glyph: "◒" },
  "media-studio": { name: "DAK Media Studio", subtitle: "Видео · музыка · фото", color: DAK_ACCENT, glyph: "◈" },
  kabon: { name: "Ka-bon", subtitle: "Финансы", color: DAK_ACCENT, glyph: "₴" },
  gloverty: { name: "Gloverty", subtitle: "Сценарии", color: DAK_ACCENT, glyph: "ϟ" },
  po: { name: "Po", subtitle: "Компас", color: DAK_ACCENT, glyph: "⌖" },
  illidia: { name: "Illidia", subtitle: "Игры", color: DAK_ACCENT, glyph: "⌘" },
  unify: { name: "Unify", subtitle: "Устройства", color: DAK_ACCENT, glyph: "∞" },
  sestem: { name: "System Atlas", subtitle: "Компоненты, связи и зрелость", color: DAK_ACCENT, glyph: "◉" },
  setupup: { name: "SetupUP", subtitle: "Первичная настройка", color: DAK_ACCENT, glyph: "✳" },
  orriganize: { name: "ORGze", subtitle: "Задачи и проекты", color: DAK_ACCENT, glyph: "▦" },
  abriganza: { name: "Abriganza", subtitle: "Архивы и файлы", color: DAK_ACCENT, glyph: "▤" },
  olaab: { name: "Olaab", subtitle: "Медиатека", color: DAK_ACCENT, glyph: "◈" },
  "concrete-thump": { name: "Concrete Thump", subtitle: "Ритм и темп", color: DAK_ACCENT, glyph: "♫" },
  "seu-beu": { name: "Seu-Beu", subtitle: "Проверка обмена", color: DAK_ACCENT, glyph: "◇" },
  "love-il": { name: "Love-IL", subtitle: "Личный дневник", color: DAK_ACCENT, glyph: "♡" },
  poi: { name: "Poi", subtitle: "Быстрые заметки", color: DAK_ACCENT, glyph: "⌖" },
  "poi-2": { name: "Poi-2", subtitle: "База знаний", color: DAK_ACCENT, glyph: "▧" },
  "po-2": { name: "Po-2", subtitle: "Маршруты и точки", color: DAK_ACCENT, glyph: "➤" },
  gamecharager: { name: "GameCharager", subtitle: "Игровая библиотека", color: DAK_ACCENT, glyph: "▣" },
  exedotexe: { name: "EXEdotEXE", subtitle: "EXE-инспектор", color: DAK_ACCENT, glyph: "E" },
  "mora-ai": { name: "Duck AI", subtitle: "Намерения и планы", color: DAK_ACCENT, glyph: "✦" },
  security: { name: "Sentinel", subtitle: "Права и доверие", color: DAK_ACCENT, glyph: "◇" },
  updates: { name: "Restore", subtitle: "Обновления и откат", color: DAK_ACCENT, glyph: "↶" },
  runtime: { name: "Bridge", subtitle: "Windows compatibility", color: DAK_ACCENT, glyph: "⇄" },
  workspace: { name: "Control", subtitle: "Среда и питание", color: DAK_ACCENT, glyph: "⌘" },
  "system-tools": { name: "Duck System Tools", subtitle: "3 системные программы · зрелость", color: DAK_ACCENT, glyph: "⌘" },
  "rcc-center": { name: "Центр автодостройки", subtitle: "Анализ поведения и недостающих функций", color: DAK_ACCENT, glyph: "✧" },
  provenance: { name: "Proof", subtitle: "Файлы и SHA-256", color: DAK_ACCENT, glyph: "⌁" },
  "mora-boost": { name: "DAK Boost", subtitle: "Игровая производительность", color: DAK_ACCENT, glyph: "⚡" },
  desktop: { name: "DAK Desktop", subtitle: "Оптимизация рабочего пространства", color: DAK_ACCENT, glyph: "▦" },
  "red-sparrow": { name: "赤雀 · Red Sparrow", subtitle: "Wuxia · постановочная лаборатория", color: DAK_ACCENT, glyph: "雀" },
  "mora-commons": { name: "DAK Commons", subtitle: "Единый центр приложений", color: DAK_ACCENT, glyph: "✣" },
  "reaper-workbench": { name: "Reaper", subtitle: "Язык и toolchain", color: DAK_ACCENT, glyph: "R" },
  "pytyliki-workbench": { name: "Pytyliki", subtitle: "Вычисления и диагностика", color: DAK_ACCENT, glyph: "P" },
  "oplague-workbench": { name: "OPlague", subtitle: "Инспекция устройств", color: DAK_ACCENT, glyph: "O" },
  "ventusample-workbench": { name: "VentuSample", subtitle: "Аудио и DSP", color: DAK_ACCENT, glyph: "V" },
  "kaskad-k3-workbench": { name: "Kaskad K3", subtitle: "Точная арифметика", color: DAK_ACCENT, glyph: "K" },
  "kaskad-research-workbench": { name: "Kaskad Research", subtitle: "Математические исследования", color: DAK_ACCENT, glyph: "∑" },
  "sam-workbench": { name: "SAM", subtitle: "Контроль CI и слияний", color: DAK_ACCENT, glyph: "S" },
  "potreby-workbench": { name: "Potreby", subtitle: "Боевая игра", color: DAK_ACCENT, glyph: "P" },
  "dind-workbench": { name: "DIND", subtitle: "Анимация и кино", color: DAK_ACCENT, glyph: "D" },
  "kungen-workbench": { name: "Kungen", subtitle: "Учебная библиотека", color: DAK_ACCENT, glyph: "教" },
  "noi-workbench": { name: "Noi", subtitle: "Видео и изображение", color: DAK_ACCENT, glyph: "N" },
  "builder-upt-workbench": { name: "Builder-UPT", subtitle: "Сборка и доставка", color: DAK_ACCENT, glyph: "B" }
};

const SUITE_APP_ALIASES = Object.freeze({
  cockos: "ventusample-workbench",
  "concrete-thump": "ventusample-workbench",
  orriganize: "projects",
  abriganza: "abriganza",
  olaab: "kavun",
  "gamecharager": "illidia",
  "exedotexe": "duckbridge",
  "mora-boost": "oplague-workbench",
  "mora-commons": "overview",
  "desktop": "desktop",
  "runtime": "duckbridge",
  "provenance": "provenance",
  "poi": "poi",
  "poi-2": "poi-2",
  "po-2": "po",
  "love-il": "love-il",
  "seu-beu": "seu-beu",
  "red-sparrow": "red-sparrow",
  "setupup": "workspace",
  "sestem": "overview",
  "dak-store": "overview",
  "reaper-terminal": "terminal",
  "expedition": "files",
  "mora-control-center": "workspace",
  "settings": "workspace"
});

const windowLayer = document.getElementById("window-layer");
const activeAppLabel = document.getElementById("active-app");
const toastElement = document.getElementById("toast");
let nextZIndex = 10;
let toastTimeout = null;


let preferences = loadPreferences();
let pendingIntentPlan = null;
let dakSystemRegistry = null;

import { normalizeLocaleTag, resolveLocaleMessages, resolveLocaleDirection } from "./i18n/locale-runtime.v1.js";

const LOCALE_KEY = "DAK.mora.locale.v1";
const LOCALE_TEXT = {
  "ru-RU": { desktop:"Рабочий стол", system:"Система", systemStatus:"Состояние системы", dateContext:"РАБОЧЕЕ ПРОСТРАНСТВО", welcome:"Спокойный вечер начинается с порядка.", yourSpace:"ВАШЕ ПРОСТРАНСТВО", applications:"Приложения", appsCount:"ЕДИНАЯ СРЕДА DAK", dock:"Панель приложений", audio:"Звук и запись", photos:"Фотографии", finance:"Финансы", routines:"Сценарии", compass:"Компас", games:"Игры", devices:"Устройства", expensesToday:"РАСХОДЫ СЕГОДНЯ", devicesLabel:"УСТРОЙСТВА", connected:"подключено", offline:"ОФЛАЙН" },
  "zh-CN": { desktop:"桌面", system:"系统", systemStatus:"系统状态", dateContext:"工作空间", welcome:"让宁静的夜晚从井然有序开始。", yourSpace:"您的空间", applications:"应用程序", appsCount:"DAK 统一工作空间", dock:"应用程序坞", audio:"音频与录音", photos:"照片", finance:"财务", routines:"场景", compass:"指南针", games:"游戏", devices:"设备", expensesToday:"今日支出", devicesLabel:"设备", connected:"已连接", offline:"离线" }
};
function readLocale() {
  try { const value = localStorage.getItem(LOCALE_KEY); return value === "zh-CN" || value === "ru-RU" ? value : "ru-RU"; }
  catch { return "ru-RU"; }
}

const [localeRegistry, commonCatalogSet, moraCatalogSet] = await Promise.all([
  readJsonCatalog("./i18n/languages.v1.json"),
  readJsonCatalog("./i18n/catalogs.v1.json"),
  readJsonCatalog("./i18n/mora.v1.json")
]);

let localeTags = Array.isArray(localeRegistry?.languages)
  ? localeRegistry.languages
  : ["en", "ru", "uk", "zh-Hans", "ar"];
let translatedLocaleTags = Array.isArray(localeRegistry?.translationLocales)
  ? localeRegistry.translationLocales
  : ["en", "ru", "uk", "zh-Hans", "ar"];
const commonLocaleCatalogs = commonCatalogSet?.locales || {};
const moraLocaleCatalogs = moraCatalogSet?.locales || {};

const PACK_INDEX_ID = "i18n.packs.index";
const PACK_STORAGE_PREFIX = "i18n.pack.";
const MAX_LANGUAGE_PACK_BYTES = 240 * 1024;
const installedLanguagePacks = new Map();
let pendingLanguagePack = null;

function validateLanguagePack(pack) {
  return validateLanguagePackDocument(pack, {
    common: commonLocaleCatalogs.en?.messages || {},
    mora: moraLocaleCatalogs.en?.messages || {}
  });
}

function applyLanguagePack(pack) {
  const commonEntry = {
    name: pack.name,
    direction: pack.direction,
    status: pack.coverage,
    messages: { ...pack.messages.common }
  };
  const moraEntry = {
    name: pack.name,
    direction: pack.direction,
    status: pack.coverage,
    messages: { ...pack.messages.mora }
  };
  commonLocaleCatalogs[pack.locale] = commonEntry;
  moraLocaleCatalogs[pack.locale] = moraEntry;
  if (!localeTags.includes(pack.locale)) localeTags = [...localeTags, pack.locale];
  if (!translatedLocaleTags.includes(pack.locale)) translatedLocaleTags = [...translatedLocaleTags, pack.locale];
  installedLanguagePacks.set(pack.locale, pack.coverage);
}

async function loadInstalledLanguagePacks() {
  try {
    const index = await readLocalDocument(PACK_INDEX_ID);
    const locales = Array.isArray(index?.locales) ? index.locales.slice(0, 350) : [];
    for (const locale of locales) {
      if (typeof locale !== "string") continue;
      try {
        const raw = await readLocalDocument(PACK_STORAGE_PREFIX + locale);
        const pack = validateLanguagePack(raw);
        if (pack.locale !== locale) continue;
        applyLanguagePack(pack);
      } catch {
        // A corrupt or unsupported pack is ignored; the bundled fallback remains available.
      }
    }
  } catch {
    // Local pack storage is optional; the bundled catalogs remain available.
  }
}

await loadInstalledLanguagePacks();

function describeInstalledPack(locale) {
  const coverage = installedLanguagePacks.get(locale);
  if (!coverage) return "";
  const messageId = coverage === "complete" ? "workspace.packComplete" : "workspace.packPartial";
  const message = moraLocaleCatalogs[locale]?.messages?.[messageId];
  return typeof message === "string" ? message
    : coverage === "complete"
      ? "A reviewed pack covers every common and Mora catalog key."
      : "A reviewed partial pack is installed. Untranslated catalog keys fall back to English.";
}

function refreshLocalePicker(panel) {
  const select = panel?.querySelector("[data-locale-select]");
  if (!select) return;
  const selected = currentLocale;
  select.innerHTML = languageOptionsMarkup();
  select.value = selected;
}


const WORKSPACE_TEXT = {
  en: {
    heading: "Duck workspace", language: "Interface language",
    help: "Choose one of 350 registered languages. Catalog-backed strings fall back to English; some app and native surfaces still retain their existing source text.",
    resources: "Resource profile", resourcesHelp: "Desktop preference only; it does not control the kernel scheduler.",
    saver: "Saver", balanced: "Balanced", performance: "Performance",
    focus: "Focus mode", focusHelp: "Reduce secondary interface elements",
    motion: "Reduce motion", motionHelp: "Reduce decorative transitions and movement",
    enabled: "On", disabled: "Off",
    shellHelp: "Responsive layout and accessibility preferences apply to the desktop shell. Hardware profiles, VRR and NPU scheduling require native services.",
    local: "Settings are stored in this browser profile."
  },
  ru: {
    heading: "Рабочая среда Duck", language: "Язык интерфейса",
    help: "Выберите один из 350 зарегистрированных языков. Строки из каталогов без перевода показываются на английском; часть экранов приложений и нативной ОС пока остаётся на исходном языке.",
    resources: "Профиль ресурсов", resourcesHelp: "Настройка оболочки; не управляет планировщиком ядра.",
    saver: "Экономия", balanced: "Баланс", performance: "Производительность",
    focus: "Режим фокуса", focusHelp: "Приглушить второстепенные элементы интерфейса",
    motion: "Снижение движения", motionHelp: "Убрать декоративные переходы и перемещения",
    enabled: "Включено", disabled: "Выключено",
    shellHelp: "Адаптивная сетка и доступность работают в оболочке. Аппаратные профили, VRR и NPU требуют нативных служб.",
    local: "Настройки хранятся локально в профиле браузера."
  },
  uk: {
    heading: "Робочий простір Duck", language: "Мова інтерфейсу",
    help: "Виберіть одну з 350 зареєстрованих мов. Неперекладені рядки з каталогів показуються англійською; частина екранів застосунків і нативної ОС поки залишається мовою джерела.",
    resources: "Профіль ресурсів", resourcesHelp: "Налаштування оболонки; не керує планувальником ядра.",
    saver: "Економія", balanced: "Збалансований", performance: "Продуктивність",
    focus: "Режим фокусування", focusHelp: "Приховати другорядні елементи інтерфейсу",
    motion: "Зменшити рух", motionHelp: "Прибрати декоративні переходи й переміщення",
    enabled: "Увімкнено", disabled: "Вимкнено",
    shellHelp: "Адаптивна сітка й доступність працюють в оболонці. Апаратні профілі, VRR і NPU потребують нативних служб.",
    local: "Налаштування зберігаються локально в профілі браузера."
  },
  "zh-Hans": {
    heading: "Duck 工作空间", language: "界面语言",
    help: "从 350 种已登记语言中选择。目录中的缺失字符串回退到英语；部分应用和原生系统界面仍保留现有源语言文本。",
    resources: "资源配置", resourcesHelp: "仅影响桌面偏好，不控制内核调度。",
    saver: "节能", balanced: "均衡", performance: "性能",
    focus: "专注模式", focusHelp: "弱化次要界面元素",
    motion: "减少动态效果", motionHelp: "减少装饰性过渡和移动",
    enabled: "已开启", disabled: "已关闭",
    shellHelp: "响应式布局和无障碍偏好在桌面外壳中生效。硬件配置、VRR 与 NPU 调度仍需原生系统服务。",
    local: "设置保存在当前浏览器配置中。"
  },
  ar: {
    heading: "مساحة عمل Duck", language: "لغة الواجهة",
    help: "اختر لغة من بين 350 لغة مسجلة. تعود النصوص الموجودة في الكتالوجات إلى الإنجليزية عند غياب الترجمة؛ وقد تظل بعض شاشات التطبيقات والنظام الأصلية بلغتها الحالية.",
    resources: "ملف الموارد", resourcesHelp: "تفضيل لسطح المكتب فقط؛ لا يتحكم بجدولة النواة.",
    saver: "توفير الطاقة", balanced: "متوازن", performance: "الأداء",
    focus: "وضع التركيز", focusHelp: "تقليل عناصر الواجهة الثانوية",
    motion: "تقليل الحركة", motionHelp: "تقليل الانتقالات والحركة الزخرفية",
    enabled: "مفعّل", disabled: "متوقف",
    shellHelp: "تعمل تفضيلات التخطيط وإمكانية الوصول داخل الواجهة. تتطلب ملفات الأجهزة وVRR وجدولة NPU خدمات أصلية.",
    local: "تُحفظ الإعدادات محليًا في ملف المتصفح."
  }
};

const WORKSPACE_MESSAGE_IDS = {
  heading: "workspace.heading",
  language: "common.settings.language",
  help: "common.settings.languageHelp",
  resources: "workspace.resources",
  resourcesHelp: "workspace.resourcesHelp",
  saver: "workspace.saver",
  balanced: "workspace.balanced",
  performance: "workspace.performance",
  focus: "workspace.focus",
  focusHelp: "workspace.focusHelp",
  motion: "workspace.motion",
  motionHelp: "workspace.motionHelp",
  enabled: "workspace.enabled",
  disabled: "workspace.disabled",
  shellHelp: "workspace.shellHelp",
  local: "workspace.local"
};

function workspaceText(key) {
  const dictionary = WORKSPACE_TEXT[currentLocale] || WORKSPACE_TEXT.en;
  const messageId = WORKSPACE_MESSAGE_IDS[key];
  if (messageId) {
    const translated = moraMessages[messageId] ?? commonMessages[messageId];
    if (typeof translated === "string") return translated;
  }
  return dictionary[key] || WORKSPACE_TEXT.en[key] || key;
}

function refreshLocaleMessages() {
  commonMessages = resolveLocaleMessages(commonLocaleCatalogs, currentLocale, "en");
  moraMessages = resolveLocaleMessages(moraLocaleCatalogs, currentLocale, "en");
}

let commonMessages = {};
let moraMessages = {};

function translateMora(key, fallback = key) {
  const value = moraMessages[key];
  return typeof value === "string" ? value : fallback;
}

function translateCommon(key, fallback = key) {
  const value = commonMessages[key];
  return typeof value === "string" ? value : fallback;
}

function escapeHtml(value) {
  return String(value).replace(/[&<>"']/g, (character) => ({
    "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;", "'": "&#39;"
  })[character]);
}

function localeDisplayName(tag) {
  try {
    const displayNames = new Intl.DisplayNames([currentLocale], { type: "language" });
    return displayNames.of(tag) || tag;
  } catch {
    return tag;
  }
}

function languageOptionsMarkup() {
  const visibleTags = localeTags.includes(currentLocale) ? localeTags : [...localeTags, currentLocale];
  const options = visibleTags.map((tag) => ({ tag, name: localeDisplayName(tag) }));
  try {
    const collator = new Intl.Collator(currentLocale, { usage: "sort", sensitivity: "base" });
    options.sort((left, right) => collator.compare(left.name, right.name) || left.tag.localeCompare(right.tag));
  } catch {
    options.sort((left, right) => left.tag.localeCompare(right.tag));
  }
  return options.map(({ tag, name }) =>
    '<option value="' + escapeHtml(tag) + '"' + (tag === currentLocale ? " selected" : "") +
    '>' + escapeHtml(name) + ' · ' + escapeHtml(tag) + '</option>'
  ).join("");
}

function localeStatusText() {
  const installed = describeInstalledPack(currentLocale);
  if (installed) return installed;

  if (translatedLocaleTags.includes(currentLocale)) {
    const messages = {
      en: "A core catalog exists for this language; system apps and native OS surfaces still need complete translation and review.",
      ru: "Для этого языка есть базовый каталог; системные приложения и нативные экраны ОС ещё требуют полного перевода и проверки.",
      uk: "Для цієї мови є базовий каталог; системні застосунки й нативні екрани ОС ще потребують повного перекладу та перевірки.",
      "zh-Hans": "此语言已有核心目录；系统应用和原生操作系统界面仍需完整翻译与审核。",
      ar: "يتوفر كتالوج أساسي لهذه اللغة؛ لا تزال تطبيقات النظام وواجهات نظام التشغيل الأصلية بحاجة إلى ترجمة ومراجعة كاملتين。"
    };
    return messages[currentLocale] || messages.en;
  }
  const messages = {
    ru: "Полного пакета для этого языка ещё нет. Каталожные строки используют английский fallback; другие экраны могут оставаться на исходном языке.",
    uk: "Повного пакета для цієї мови ще немає. Рядки каталогів використовують англійський fallback; інші екрани можуть залишатися мовою джерела.",
    "zh-Hans": "此语言尚无完整语言包。目录中的缺失字符串回退到英语；其他界面可能仍使用源语言。",
    ar: "لا تتوفر حزمة كاملة لهذه اللغة بعد. تعود نصوص الكتالوج غير المترجمة إلى الإنجليزية؛ وقد تظل الواجهات الأخرى بلغة المصدر。"
  };
  return messages[currentLocale] || "No reviewed pack is installed. Catalog-backed strings fall back to English; other surfaces may retain their source language.";
}

function readLocale() {
  try {
    const saved = localStorage.getItem(LOCALE_KEY);
    return normalizeLocaleTag(saved || "ru", localeTags, true) || "ru";
  } catch {
    return "ru";
  }
}

let currentLocale = readLocale();
refreshLocaleMessages();

function applyChromeLocale() {
  document.documentElement.lang = currentLocale;
  document.documentElement.dir = resolveLocaleDirection(localeRegistry, currentLocale, {
    ...commonLocaleCatalogs,
    ...moraLocaleCatalogs
  });
  document.querySelectorAll("[data-i18n]").forEach((element) => {
    if (!element.dataset.i18nSource) element.dataset.i18nSource = element.textContent;
    const key = element.dataset.i18n;
    const fallback = translateCommon(key, element.dataset.i18nSource);
    element.textContent = translateMora(key, fallback);
  });
  document.querySelectorAll("[data-i18n-aria]").forEach((element) => {
    if (!element.dataset.i18nAriaSource) element.dataset.i18nAriaSource = element.getAttribute("aria-label") || "";
    const key = element.dataset.i18nAria;
    element.setAttribute("aria-label", translateCommon(key, element.dataset.i18nAriaSource));
  });
  if (windowLayer.querySelectorAll(".app-window").length === 0) {
    activeAppLabel.textContent = translateMora("desktop", "Desktop");
  }
}

function setLocale(requestedLocale) {
  const locale = normalizeLocaleTag(requestedLocale, localeTags);
  if (!locale) {
    showToast(translateMora("localeInvalid", "Invalid language tag."));
    return false;
  }
  try {
    localStorage.setItem(LOCALE_KEY, locale);
  } catch {
    showToast(translateMora("localeSaveError", "Could not save the language preference."));
    return false;
  }
  currentLocale = locale;
  refreshLocaleMessages();
  applyChromeLocale();
  updateClock();
  const control = findDakSystemPanelWindow("workspace");
  if (control) control.querySelector(".window-body").innerHTML = panelMarkup("workspace");
  const suite = windowLayer.querySelector(".duck-suite-window");
  const suiteContent = suite && suite.querySelector(".duck-suite-content[data-suite-module=\"workspace\"]");
  if (suiteContent && typeof suite.__openSuiteSection === "function") suite.__openSuiteSection("workspace");
  updateWorkspacePanel();
  const sparrow = findDakSystemPanelWindow("red-sparrow");
  if (sparrow) {
    const note = sparrow.querySelector("[data-red-sparrow-note]")?.value || "";
    sparrow.querySelector(".window-body").innerHTML = redSparrowPanelMarkup();
    const input = sparrow.querySelector("[data-red-sparrow-note]");
    if (input) input.value = note;
    initRedSparrowPanel(sparrow);
  }
  showToast(translateMora("localeChanged", "Interface language changed."));
  return true;
}

function applyPreferences() {
  document.documentElement.classList.toggle("reduce-motion", preferences.appearance.reducedMotion);
  document.documentElement.dataset.theme = "DAK";
  document.body.classList.toggle("focus-mode", preferences.focusMode);
  document.documentElement.dataset.powerProfile = preferences.powerProfile;
  document.documentElement.dataset.cursorTheme = preferences.cursor.themeId;
  document.documentElement.style.setProperty("--dak-cursor-size", preferences.cursor.sizePx + "px");
  document.documentElement.classList.toggle(
    "cursor-reduced-motion",
    preferences.cursor.reducedMotion || preferences.appearance.reducedMotion
  );

}

function persistPreferences() {
  preferences = normalizePreferences(preferences);
  savePreferences(preferences);
  applyPreferences();
}

function capabilityRow(id, title, description) {
  const enabled = preferences.permissions[id] === true;
  return '<div class="permission-row"><div class="permission-copy"><strong>' + title +
    '</strong><span>' + description + '</span></div><button class="permission-toggle" data-capability="' +
    id + '" aria-pressed="' + String(enabled) + '">' + (enabled ? "Разрешено в профиле" : "Запрещено") + '</button></div>';
}

function profileButton(id, title) {
  const active = preferences.powerProfile === id;
  return '<button class="profile-choice' + (active ? ' active' : '') +
    '" data-power-profile="' + id + '" aria-pressed="' + String(active) + '">' + title + '</button>';
}

function cursorToggleMarkup(key, title, value) {
  const enabled = value === true;
  return '<div class="permission-row cursor-setting-row"><div class="permission-copy"><strong>' + title +
    '</strong></div><button type="button" class="permission-toggle" data-cursor-toggle="' + key +
    '" aria-pressed="' + String(enabled) + '">' + (enabled ? "Включено" : "Выключено") + '</button></div>';
}

function cursorStudioMarkup() {
  const p = preferences.cursor;
  const options = CURSOR_THEMES.map(([id, name]) =>
    '<option value="' + id + '"' + (p.themeId === id ? " selected" : "") + '>' + name + '</option>'
  ).join("");
  const accent = CURSOR_THEME_COLORS[p.themeId] || "#FFD400";
  const effectiveReducedMotion = p.reducedMotion || preferences.appearance.reducedMotion || !p.animationEnabled;
  const themeName = CURSOR_THEMES.find(([id]) => id === p.themeId)?.[1] || "Моно-сигнал";
  return '<section class="cursor-studio" aria-label="Mora Cursor Studio">' +
    '<div class="cursor-studio-heading"><div><p class="window-kicker">DAK CURSOR SYSTEM · V1</p><h3>Mora Cursor Studio</h3>' +
    '<p>Один профиль курсора для Mora и системных настроек DAK.</p></div><span class="cursor-studio-count">20 THEMES · 16 ROLES</span></div>' +
    '<div class="cursor-preview' + (effectiveReducedMotion ? ' is-static' : '') + '" data-cursor-preview style="--cursor-accent:' + accent + '">' +
    '<span class="cursor-preview-glyph" aria-hidden="true">➤</span><div><strong>Предпросмотр профиля</strong><small data-cursor-preview-name>' + themeName + ' · ' + p.sizePx + ' px</small></div></div>' +
    '<div class="cursor-studio-grid">' +
    '<label class="cursor-field"><span>Тема курсора</span><select data-cursor-field="themeId">' + options + '</select></label>' +
    '<label class="cursor-field"><span>Масштабирование</span><select data-cursor-field="scaleMode"><option value="system"' + (p.scaleMode === "system" ? " selected" : "") + '>По масштабу дисплея</option><option value="fixed"' + (p.scaleMode === "fixed" ? " selected" : "") + '>Фиксированный размер</option></select></label>' +
    '<label class="cursor-range-field"><span>Размер указателя</span><output data-cursor-value="sizePx">' + p.sizePx + ' px</output><input type="range" min="16" max="96" step="2" value="' + p.sizePx + '" data-cursor-field="sizePx"></label>' +
    '<label class="cursor-range-field"><span>Скорость анимации</span><output data-cursor-value="animationSpeedPercent">' + p.animationSpeedPercent + '%</output><input type="range" min="25" max="200" step="5" value="' + p.animationSpeedPercent + '" data-cursor-field="animationSpeedPercent"></label></div>' +
    cursorToggleMarkup("animationEnabled","Анимация темы",p.animationEnabled) +
    cursorToggleMarkup("reducedMotion","Уменьшить движение",p.reducedMotion) +
    cursorToggleMarkup("highContrast","Высокая контрастность",p.highContrast) +
    cursorToggleMarkup("outlineEnabled","Чёткая обводка",p.outlineEnabled) +
    cursorToggleMarkup("trailEnabled","След указателя",p.trailEnabled) +
    '<p class="cursor-studio-note" data-cursor-status>Профиль сохраняется локально. Нативный адаптер композитора пока не подключён: здесь доступны настройки и предпросмотр, а не системное переключение курсора.</p>' +
    '<button type="button" class="subtle-button cursor-reset" data-action="reset-cursor-profile">Сбросить профиль курсора</button></section>';
}

function recoveryStatus() {
  try {
    const raw = localStorage.getItem(RECOVERY_KEY);
    if (!raw) return "Точка восстановления оболочки ещё не создана.";
    const snapshot = validateRecoverySnapshot(JSON.parse(raw));
    return snapshot ? "Последняя точка оболочки: " + new Date(snapshot.createdAt).toLocaleString("ru-RU") : "Сохранённая точка повреждена или имеет неизвестную версию.";
  } catch {
    return "Хранилище браузера недоступно.";
  }
}

function renderIntentPlan(appWindow, plan) {
  const preview = appWindow.querySelector("[data-intent-preview]");
  const steps = appWindow.querySelector("[data-intent-steps]");
  const status = appWindow.querySelector("[data-intent-status]");
  const approve = appWindow.querySelector('[data-action="approve-intent"]');
  steps.replaceChildren();

  if (!plan || !plan.ok) {
    preview.hidden = true;
    approve.disabled = true;
    status.textContent = plan ? plan.message : "План не подготовлен.";
    return;
  }

  for (const action of plan.actions) {
    const item = document.createElement("li");
    item.textContent = action.label;
    steps.appendChild(item);
  }
  preview.hidden = false;
  approve.disabled = false;
  status.textContent = plan.summary;
}

function executeApprovedPlan() {
  if (!pendingIntentPlan || !pendingIntentPlan.ok) return;
  const appsToOpen = [];

  for (const action of pendingIntentPlan.actions) {
    if (action.type === "open-app" && appDefinitions[action.appId]) {
      appsToOpen.push(action.appId);
    } else if (action.type === "set" && action.setting === "focusMode") {
      preferences.focusMode = action.value === true;
    } else if (action.type === "set" && action.setting === "powerProfile" &&
               ["saver", "balanced", "performance"].includes(action.value)) {
      preferences.powerProfile = action.value;
    } else if (action.type === "set" && action.setting === "reducedMotion") {
      preferences.appearance.reducedMotion = action.value === true;
    }
  }

  persistPreferences();
  pendingIntentPlan = null;
  const agentWindow = windowLayer.querySelector('[data-window="mora-ai"]') ||
    windowLayer.querySelector('.duck-suite-content[data-suite-module="mora-ai"]');
  if (agentWindow) {
    renderIntentPlan(agentWindow, null);
    agentWindow.querySelector("[data-intent-status]").textContent = "Подтверждённые локальные настройки применены.";
  }
  for (const appId of appsToOpen) openApp(appId);
  showToast("План DAK выполнен");
}

function setRecoveryStatus(message) {
  const status = windowLayer.querySelector('[data-window="updates"] [data-recovery-status]') ||
    windowLayer.querySelector('.duck-suite-content[data-suite-module="updates"] [data-recovery-status]');
  if (status) status.textContent = message;
}

function updateSecurityPanel() {
  const panel = windowLayer.querySelector('[data-window="security"]') ||
    windowLayer.querySelector('.duck-suite-content[data-suite-module="security"]');
  if (!panel) return;
  panel.querySelectorAll("[data-capability]").forEach((button) => {
    const enabled = preferences.permissions[button.dataset.capability] === true;
    button.setAttribute("aria-pressed", String(enabled));
    button.textContent = enabled ? "Разрешено в профиле" : "Запрещено";
  });
}

function updateWorkspacePanel() {
  const panel = windowLayer.querySelector('[data-window="workspace"]') ||
    windowLayer.querySelector('.duck-suite-content[data-suite-module="workspace"]');
  if (!panel) return;
  const localeSelect = panel.querySelector("[data-locale-select]");
  if (localeSelect) localeSelect.value = currentLocale;
  const localeStatus = panel.querySelector("[data-locale-status]");
  if (localeStatus) localeStatus.textContent = localeStatusText();
  panel.querySelectorAll("[data-power-profile]").forEach((button) => {
    const active = button.dataset.powerProfile === preferences.powerProfile;
    button.classList.toggle("active", active);
    button.setAttribute("aria-pressed", String(active));
  });
  panel.querySelectorAll("[data-setting]").forEach((button) => {
    const enabled = button.dataset.setting === "focusMode"
      ? preferences.focusMode
      : preferences.appearance.reducedMotion;
    button.setAttribute("aria-pressed", String(enabled));
    button.textContent = enabled
      ? workspaceText("enabled")
      : workspaceText("disabled");
  });
  panel.querySelectorAll("[data-cursor-field]").forEach((field) => {
    const key = field.dataset.cursorField;
    if (Object.hasOwn(preferences.cursor, key)) field.value = String(preferences.cursor[key]);
  });
  panel.querySelectorAll("[data-cursor-toggle]").forEach((button) => {
    const enabled = preferences.cursor[button.dataset.cursorToggle] === true;
    button.setAttribute("aria-pressed", String(enabled));
    button.textContent = enabled ? "Включено" : "Выключено";
  });
  const preview = panel.querySelector("[data-cursor-preview]");
  if (preview) {
    preview.style.setProperty("--cursor-accent", CURSOR_THEME_COLORS[preferences.cursor.themeId] || "#FFD400");
    const theme = CURSOR_THEMES.find(([id]) => id === preferences.cursor.themeId);
    const name = preview.querySelector("[data-cursor-preview-name]");
    if (name) name.textContent = (theme ? theme[1] : "Моно-сигнал") + " · " + preferences.cursor.sizePx + " px";
    preview.classList.toggle("is-static", preferences.cursor.reducedMotion || preferences.appearance.reducedMotion || !preferences.cursor.animationEnabled);
  }
  panel.querySelectorAll("[data-cursor-value]").forEach((output) => {
    const key = output.dataset.cursorValue;
    output.textContent = preferences.cursor[key] + (key === "sizePx" ? " px" : "%");
  });
}


const EXTENSION_STORAGE_PREFIX = "DAK.mora.extension.";
const EXTENSION_APP_IDS = new Set([
  "orriganize", "olaab", "love-il", "poi", "poi-2", "po-2", "gamecharager"
]);

function extensionStorageKey(appId) {
  return EXTENSION_STORAGE_PREFIX + appId + ".v1";
}

function loadExtensionEntries(appId) {
  try {
    const value = JSON.parse(localStorage.getItem(extensionStorageKey(appId)) || "[]");
    return Array.isArray(value) ? value.filter((entry) => typeof entry === "string").slice(0, 100) : [];
  } catch {
    return [];
  }
}

function saveExtensionEntries(appId, entries) {
  try {
    localStorage.setItem(extensionStorageKey(appId), JSON.stringify(entries.slice(0, 100)));
    return true;
  } catch {
    return false;
  }
}

function renderExtensionEntries(appWindow) {
  const list = appWindow.querySelector("[data-extension-list]");
  if (!list) return;
  const appId = list.dataset.extensionList;
  const entries = loadExtensionEntries(appId);
  list.replaceChildren();

  if (entries.length === 0) {
    const empty = document.createElement("li");
    empty.className = "extension-empty";
    empty.textContent = "Пока пусто. Записи сохраняются только в этом профиле DAK.";
    list.append(empty);
    return;
  }

  entries.forEach((entry, index) => {
    const item = document.createElement("li");
    item.className = "extension-entry";
    const value = document.createElement("span");
    value.className = "extension-entry-text";
    value.textContent = entry;
    const remove = document.createElement("button");
    remove.type = "button";
    remove.className = "extension-entry-remove";
    remove.dataset.extensionRemove = String(index);
    remove.dataset.extensionApp = appId;
    remove.textContent = "Удалить";
    remove.setAttribute("aria-label", "Удалить запись");
    item.append(value, remove);
    list.append(item);
  });
}

function localCollectionPanel(appId, kicker, title, description, placeholder, label) {
  return '<p class="window-kicker">' + kicker + '</p><h2 class="window-heading">' + title + '</h2>' +
    '<p class="window-copy">' + description + '</p>' +
    '<form class="extension-form" data-extension-form data-extension-app="' + appId + '">' +
    '<label for="extension-entry-' + appId + '">' + label + '</label>' +
    '<div class="intent-input-row"><input id="extension-entry-' + appId + '" data-extension-input maxlength="160" autocomplete="off" placeholder="' + placeholder + '">' +
    '<button class="action-button" type="submit">Добавить</button></div></form>' +
    '<ul class="extension-entry-list" data-extension-list="' + appId + '" aria-live="polite"></ul>' +
    '<p class="extension-status" data-extension-status>Записи доступны только в текущем профиле браузера.</p>';
}

function extensionPanelMarkup(appId) {
  switch (appId) {
    case "setupup": {
      let complete = false;
      try { complete = Boolean(localStorage.getItem("DAK.mora.setupup.v1")); } catch {}
      return '<p class="window-kicker">SETUPUP · МАСТЕР MORA</p><h2 class="window-heading">Настройте рабочее пространство</h2>' +
        '<p class="window-copy">Отметьте завершение локальной настройки. Установка ОС, разметка диска и настройка загрузчика здесь не выполняются.</p>' +
        '<div class="setting-block"><strong>Цветовая схема</strong><span>Единая палитра DAK: чёрный, белый и жёлтый.</span></div><div class="approval-actions"><button class="action-button" data-action="setup-complete">Завершить настройку</button></div>' +
        '<p class="extension-status" data-setup-status>' + (complete ? 'Первичная настройка DAK уже завершена.' : 'Настройка ещё не завершена.') + '</p>';
    }
    case "orriganize":
      return localCollectionPanel("orriganize","ORRIGANIZE · ПОРЯДОК ДЕЛ","Проекты и задачи","Собирайте рабочие пункты и идеи в локальном списке. Gloverty остаётся отдельным центром автоматизаций; системное расписание и синхронизация не подключены.","Новая задача или проект","Добавить пункт");
    case "abriganza":
      return '<p class="window-kicker">ABRIGANZA · АРХИВНЫЙ ИНСПЕКТОР</p><h2 class="window-heading">Проверка архивного файла</h2>' +
        '<p class="window-copy">Прочитать имя, формат и размер выбранного архива. Содержимое не извлекается, не изменяется и не отправляется в сеть.</p>' +
        '<label class="file-picker">Выбрать архив<input type="file" data-archive-file accept=".zip,.7z,.rar,.tar,.gz,.bz2,.xz"></label>' +
        '<div class="inspection-report" data-archive-report>Архив ещё не выбран.</div>' +
        '<p class="window-copy">Полноценный распаковщик требует отдельного безопасного системного сервиса.</p>';
    case "olaab":
      return localCollectionPanel("olaab","OLAAB · МЕДИАТЕКА","Подборки и медиатеги","Создавайте названия альбомов и подборок. Здесь сохраняются текстовые ссылки и метки, а не сами медиафайлы.","Название альбома или подборки","Новая подборка");
    case "concrete-thump": {
      let bpm = 150, swing = 57;
      try {
        const saved = JSON.parse(localStorage.getItem("DAK.mora.concrete-thump.v1") || "null");
        if (saved && Number.isInteger(saved.bpm) && saved.bpm >= 40 && saved.bpm <= 240 &&
            Number.isInteger(saved.swing) && saved.swing >= 50 && saved.swing <= 75) ({bpm,swing} = saved);
      } catch {}
      return '<p class="window-kicker">CONCRETE THUMP · RHYTHM LAB</p><h2 class="window-heading">Ритмический профиль</h2>' +
        '<div class="extension-range-row"><div class="extension-range-heading"><label for="beat-bpm">Темп</label><output data-beat-value="bpm">' + bpm + ' BPM</output></div>' +
        '<input id="beat-bpm" type="range" min="40" max="240" value="' + bpm + '" data-beat-range="bpm"></div>' +
        '<div class="extension-range-row"><div class="extension-range-heading"><label for="beat-swing">Swing</label><output data-beat-value="swing">' + swing + '%</output></div>' +
        '<input id="beat-swing" type="range" min="50" max="75" value="' + swing + '" data-beat-range="swing"></div>' +
        '<button class="action-button" data-action="save-beat-profile">Сохранить профиль</button>' +
        '<p class="extension-status" data-beat-status>Локальные параметры. Генерация и воспроизведение аудио не подключены.</p>';
    }
    case "seu-beu":
      return '<p class="window-kicker">SEU-BEU · SHARE REVIEW</p><h2 class="window-heading">Проверка перед обменом</h2>' +
        '<p class="window-copy">Ручной список для проверки получателя, состава передачи и срока хранения. Это не шифрование и не системная защита.</p>' +
        '<div class="extension-checklist"><label class="extension-check"><input type="checkbox" data-share-check> Получатель и адрес передачи проверены</label>' +
        '<label class="extension-check"><input type="checkbox" data-share-check> Выбраны только нужные материалы</label>' +
        '<label class="extension-check"><input type="checkbox" data-share-check> Срок хранения и использование понятны</label></div>' +
        '<button class="action-button" data-action="review-share">Проверить список</button><p class="extension-status" data-share-status>Проверка ещё не запускалась.</p>';
    case "love-il":
      return localCollectionPanel("love-il","LOVE-IL · ЛИЧНОЕ ПРОСТРАНСТВО","Заметки для себя","Личные текстовые записи остаются в профиле браузера. Облачная синхронизация и медицинские функции не предполагаются.","Новая личная запись","Сохранить заметку");
    case "poi":
      return localCollectionPanel("poi","POI · QUICK CAPTURE","Быстрые заметки","Сохраняйте короткие мысли отдельно от проектных списков Orriganize.","Быстрая заметка","Добавить заметку");
    case "poi-2":
      return localCollectionPanel("poi-2","POI-2 · KNOWLEDGE CARDS","Карточки знаний","Личная база коротких справок в текущем браузерном профиле; системная индексация не подключена.","Новая карточка знаний","Добавить карточку");
    case "po-2":
      return localCollectionPanel("po-2","PO-2 · ROUTE PLANNER","Маршрут и точки","Ручной список остановок без GPS, геолокации и навигации в реальном времени.","Название точки или остановки","Добавить точку");
    case "gamecharager":
      return localCollectionPanel("gamecharager","GAMECHARAGER · GAME DESK","Игровая библиотека","Локальные игровые профили и read-only инспекция выбранного файла. Запуск игр и установка драйверов не выполняются.","Название игры или профиль","Добавить игру") +
        '<div class="setting-block"><strong>Проверка исполняемого файла</strong><label class="file-picker">Выбрать EXE или ELF<input type="file" data-executable-file accept=".exe,.dll,.elf"></label><div class="inspection-report" data-runtime-report>Файл ещё не выбран.</div></div>';
    case "exedotexe":
      return '<p class="window-kicker">EXEDOTEXE · EXECUTABLE INSPECTOR</p><h2 class="window-heading">Инспекция EXE и DLL</h2>' +
        '<p class="window-copy">Локальная проверка заголовка PE/ELF и контрольной суммы файла. Файл не запускается и не отправляется на сервер.</p>' +
        '<label class="file-picker">Выбрать исполняемый файл<input type="file" data-executable-file accept=".exe,.dll,.elf"></label>' +
        '<div class="inspection-report" data-runtime-report>Файл ещё не выбран.</div>' +
        '<div class="system-notice warning"><span class="notice-dot"></span><span>Это не антивирус, не проверка подписи издателя и не Windows runtime.</span></div>';
    default:
      return extensionPanelMarkup(appId);
  }
}

function commonsPanelMarkup() {
  const filters = MORA_COMMONS_CATEGORIES.map((category) =>
    '<button class="commons-filter" type="button" data-commons-filter="' + category.id +
    '" aria-pressed="false">' + category.title + '</button>'
  ).join("");

  return '<p class="window-kicker">MORA COMMONS · ЕДИНЫЙ КАТАЛОГ</p>' +
    '<h2 class="window-heading">Пространство возможностей</h2>' +
    '<p class="commons-intro">Пятнадцать направлений собраны по задачам, а не по полу. Каждый инструмент открыт каждому пользователю. Настраивайте каталог под свои интересы.</p>' +
    '<label class="commons-search"><span aria-hidden="true">⌕</span><input type="search" data-commons-search placeholder="Поиск по названию, функциям и ключевым словам" aria-label="Поиск приложений DAK Commons"></label>' +
    '<div class="commons-filters" data-commons-filters aria-label="Категории приложений">' +
    '<button class="commons-filter" type="button" data-commons-filter="all" aria-pressed="true">Все приложения</button>' +
    filters +
    '</div>' +
    '<p class="commons-count" data-commons-count aria-live="polite">Показано 15 приложений</p>' +
    '<div class="commons-grid" data-commons-grid></div>' +
    '<section class="commons-detail" data-commons-detail aria-live="polite" hidden></section>' +
    '<p class="window-copy">Каталог и избранное работают локально. Карточки описывают спецификации новых продуктов; отдельные исполняемые модули ещё не подключены.</p>';
}

function loadCommonsFavorites() {
  try {
    const stored = JSON.parse(localStorage.getItem("mora.commons.favorites.v1") || "[]");
    const knownIds = new Set(MORA_COMMONS_APPS.map((app) => app.id));
    return new Set(Array.isArray(stored) ? stored.filter((id) => knownIds.has(id)) : []);
  } catch {
    return new Set();
  }
}

let commonsFavorites = loadCommonsFavorites();

function saveCommonsFavorites() {
  try {
    localStorage.setItem("mora.commons.favorites.v1", JSON.stringify([...commonsFavorites]));
    return true;
  } catch {
    showToast("Избранное недоступно в этом профиле браузера");
    return false;
  }
}

function makeCommonsText(tagName, className, value) {
  const element = document.createElement(tagName);
  if (className) element.className = className;
  element.textContent = value;
  return element;
}

function renderCommonsDetails(detailPanel, app) {
  detailPanel.replaceChildren();

  const category = MORA_COMMONS_CATEGORIES.find((item) => item.id === app.category);
  const header = document.createElement("div");
  header.className = "commons-detail-head";
  header.appendChild(makeCommonsText("h3", "", app.name));

  const close = makeCommonsText("button", "commons-detail-close", "×");
  close.type = "button";
  close.dataset.commonsCloseDetail = "true";
  close.setAttribute("aria-label", "Закрыть описание приложения");
  header.appendChild(close);
  detailPanel.appendChild(header);

  detailPanel.appendChild(makeCommonsText("p", "commons-card-category", category ? category.title : ""));
  detailPanel.appendChild(makeCommonsText("p", "", app.description));

  const list = document.createElement("ul");
  for (const capability of app.capabilities) {
    list.appendChild(makeCommonsText("li", "", capability));
  }
  detailPanel.appendChild(list);

  detailPanel.appendChild(makeCommonsText(
    "p",
    "commons-detail-status",
    "Статус: спецификация. Каталог DAK Commons работает, но отдельный исполняемый модуль этого приложения ещё не подключён."
  ));
  detailPanel.hidden = false;
}

function initializeCommonsPanel(appWindow) {
  const search = appWindow.querySelector("[data-commons-search]");
  const filters = appWindow.querySelector("[data-commons-filters]");
  const grid = appWindow.querySelector("[data-commons-grid]");
  const count = appWindow.querySelector("[data-commons-count]");
  const details = appWindow.querySelector("[data-commons-detail]");
  let activeCategory = "all";

  function renderGrid() {
    const matches = filterCommonsApps(search.value, activeCategory);
    grid.replaceChildren();

    count.textContent = "Показано " + matches.length + " из " + MORA_COMMONS_APPS.length;

    if (!matches.length) {
      grid.appendChild(makeCommonsText("p", "commons-empty", "Ничего не найдено. Измените запрос или выберите другую категорию."));
      details.hidden = true;
      return;
    }

    for (const app of matches) {
      const category = MORA_COMMONS_CATEGORIES.find((item) => item.id === app.category);
      const card = document.createElement("article");
      card.className = "commons-card";

      const top = document.createElement("div");
      top.className = "commons-card-top";
      top.appendChild(makeCommonsText("span", "commons-card-glyph", app.glyph));

      const isFavorite = commonsFavorites.has(app.id);
      const favorite = makeCommonsText("button", "commons-favorite", isFavorite ? "★" : "☆");
      favorite.type = "button";
      favorite.dataset.commonsFavorite = app.id;
      favorite.setAttribute("aria-pressed", String(isFavorite));
      favorite.setAttribute(
        "aria-label",
        (isFavorite ? "Убрать из избранного: " : "Добавить в избранное: ") + app.name
      );
      top.appendChild(favorite);
      card.appendChild(top);

      card.appendChild(makeCommonsText("h3", "", app.name));
      card.appendChild(makeCommonsText("span", "commons-card-category", category ? category.title : ""));
      card.appendChild(makeCommonsText("p", "", app.subtitle));
      card.appendChild(makeCommonsText("p", "", app.description));

      const actions = document.createElement("div");
      actions.className = "commons-card-actions";
      const detailsButton = makeCommonsText("button", "", "Подробнее");
      detailsButton.type = "button";
      detailsButton.dataset.commonsDetails = app.id;
      actions.appendChild(detailsButton);
      card.appendChild(actions);
      grid.appendChild(card);
    }
  }

  filters.addEventListener("click", (event) => {
    const button = event.target.closest("[data-commons-filter]");
    if (!button) return;
    activeCategory = button.dataset.commonsFilter;
    filters.querySelectorAll("[data-commons-filter]").forEach((item) => {
      item.setAttribute("aria-pressed", String(item === button));
    });
    renderGrid();
  });

  search.addEventListener("input", renderGrid);

  grid.addEventListener("click", (event) => {
    const favorite = event.target.closest("[data-commons-favorite]");
    if (favorite) {
      const appId = favorite.dataset.commonsFavorite;
      if (commonsFavorites.has(appId)) commonsFavorites.delete(appId);
      else commonsFavorites.add(appId);
      const saved = saveCommonsFavorites();
      renderGrid();
      if (saved) {
        showToast(commonsFavorites.has(appId) ? "Добавлено в избранное" : "Убрано из избранного");
      }
      return;
    }

    const detailsButton = event.target.closest("[data-commons-details]");
    if (detailsButton) {
      const app = MORA_COMMONS_APPS.find((item) => item.id === detailsButton.dataset.commonsDetails);
      if (app) renderCommonsDetails(details, app);
    }
  });

  details.addEventListener("click", (event) => {
    if (event.target.closest("[data-commons-close-detail]")) {
      details.hidden = true;
    }
  });

  renderGrid();
}

function federatedProjectPanel(projectId) {
  const projects = {
    reaper: {
      name: "Reaper", kind: "НАТИВНЫЙ C17 TOOLCHAIN",
      summary: "Язык Reaper, компиляторная инфраструктура, CLI и FFI для пользовательских инструментов.",
      boundary: "User-space only. Это не freestanding kernel compiler и не исполняемая часть ядра DAK.",
      source: "../source-portfolio/Reaper/README.md", license: "../source-portfolio/Reaper/LICENSE",
      build: "cmake -S source-portfolio/Reaper -B build/reaper -DCMAKE_BUILD_TYPE=Release -DREAPER_BUILD_TESTS=ON",
      test: "ctest --test-dir build/reaper --output-on-failure", command: "release/bin/reaper-c"
    },
    pytyliki: {
      name: "Pytyliki", kind: "НАТИВНЫЙ C11 COMPUTE",
      summary: "Инструменты измерений, профилирования, системных отчётов и локальной диагностики.",
      boundary: "Пользовательский уровень. Инвентаризация хоста ограничена read-only операциями.",
      source: "../source-portfolio/Pytyliki/README.md", license: "../source-portfolio/Pytyliki/LICENSE",
      build: "cmake -S source-portfolio/Pytyliki -B build/pytyliki -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON",
      test: "ctest --test-dir build/pytyliki --output-on-failure", command: "release/bin/pytyliki"
    },
    oplague: {
      name: "OPlague", kind: "READ-ONLY DEVICE WORKBENCH",
      summary: "Инспекция устройств, PE/INF и driver package evidence, хешей и совместимости.",
      boundary: "Python/Tk user-space. Не устанавливает, не включает и не выгружает драйверы.",
      source: "../source-portfolio/OPlague/README.md", license: "../source-portfolio/OPlague/LICENSE",
      build: "python3 -m compileall -q source-portfolio/OPlague/oplague_app.py source-portfolio/OPlague/oplague",
      test: "cd projects/oplague && python3 -m unittest discover -s tests -v",
      command: "python3 source-portfolio/OPlague/oplague_app.py"
    },
    ventusample: {
      name: "VentuSample", kind: "C++20 · C11 DSP · QT 6",
      summary: "Генерация и обработка сэмплов, WAV/MIDI, офлайн-DSP и локальные пресеты.",
      boundary: "Пользовательский аудиосервис, offline-by-default. Не заменяет kernel audio/driver stack.",
      source: "../source-portfolio/VentuSample/README.md", license: "../source-portfolio/VentuSample/LICENSE",
      build: "cmake -S source-portfolio/VentuSample -B build/ventusample -DVENTU_BUILD_DESKTOP=ON -DVENTU_BUILD_TESTS=ON -DREAPER_SOURCE_DIR=$PWD/source-portfolio/Reaper",
      test: "ctest --test-dir build/ventusample --output-on-failure", command: "release/bin/VentuSample"
    },
    duckcut: {
      name: "DuckCut", kind: "REAPER PROJECT CONTRACT · FFMPEG MEDIA",
      summary: "Локальный видеоредактор: мультидорожечный монтаж, титры, базовые эффекты, звук и экспорт MP4/MKV/MOV.",
      boundary: "Desktop Tkinter app. Проект и команды проверяет Reaper; кодеки выполняет установленный FFmpeg. Предпросмотр кадра доступен внутри приложения, воспроизведение исходника — через FFplay.",
      source: "../apps/duckcut/README.md", license: "../LICENSE",
      build: "python3 apps/duckcut/build.py",
      test: "python3 apps/duckcut/build.py", command: "python3 apps/duckcut/app.py"
    }
  };
  const project = projects[projectId];
  if (!project) return '<h2 class="window-heading">Workbench not found</h2>';
  return '<p class="window-kicker">' + project.kind + '</p>' +
    '<h2 class="window-heading">' + project.name + '</h2>' +
    '<p class="window-copy">' + project.summary + '</p>' +
    '<div class="system-notice"><span class="notice-dot"></span><span>' + project.boundary + '</span></div>' +
    '<div class="setting-block"><strong>В релизном образе</strong><span>Полные исходники, документация и лицензия включены в каталог projects/. Сборки находятся в release/bin/ и предназначены для Linux x86_64 host.</span></div>' +
    '<div class="system-notice"><span class="notice-dot"></span><span><code>' + project.build + '</code></span></div>' +
    '<div class="system-notice"><span class="notice-dot"></span><span><code>' + project.test + '</code></span></div>' +
    '<div class="system-notice"><span class="notice-dot"></span><span>Исполняемая точка: <code>' + project.command + '</code>. DAK показывает команду как справку и не запускает её.</span></div>' +
    '<div class="approval-actions"><a class="action-button" href="' + project.source + '" target="_blank" rel="noopener">Открыть локальный README</a>' +
    '<a class="subtle-button" href="' + project.license + '" target="_blank" rel="noopener">Лицензия</a></div>' +
    '<p class="window-copy">Внешнее выполнение отключено. Запускать host-программы следует вручную после проверки целевой платформы и разрешений.</p>';
}

function dindMotionStudioPanelMarkup() {
  return '<div class="federated-project-panel"><p class="window-kicker">DIND · LOCAL ANIMATION WORKBENCH</p>' +
    '<h2 class="window-heading">DIND Motion Studio</h2>' +
    '<p class="window-copy">Покадровая студия: timeline, transform keyframes, Blender scene render, 16-bit PNG sequence, FFmpeg encode и FFprobe verification.</p>' +
    '<div class="system-notice"><span class="notice-dot"></span><span>8K UHD 7680×4320 — профиль вывода, а не гарантия скорости или качества любой сцены. Анатомическая проверка оценивает предоставленные rig/landmark данные; итоговые кадры требуют визуального контроля.</span></div>' +
    '<div class="setting-block"><strong>Подготовка</strong><span>В клоне Ivan-VHS/DIND выполните <code>python tools/restore_motion_studio.py</code>. Нужны Python 3.10+, Blender 4.x, FFmpeg и FFprobe.</span></div>' +
    '<div class="setting-block"><strong>Права</strong><span>Только выбранный проект, явный локальный render и импорт выбранного audio file. Доступ к ядру, установке драйверов, произвольному shell и сетевой инференции запрещён.</span></div>' +
    '<div class="approval-actions"><button class="action-button" type="button" data-action="launch-dind-motion-studio">Открыть в Native Mora</button>' +
    '<a class="subtle-button" href="https://github.com/Ivan-VHS/DIND" target="_blank" rel="noopener">DIND repository</a></div>' +
    '<p class="window-copy" data-motion-studio-launch-status role="status" aria-live="polite">Запуск доступен в Native Mora после восстановления исходников и установки локальных инструментов.</p></div>';
}

const RCC_BROWSER_USAGE_KEY = "DAK.mora.rcc.usage.v1";
const RCC_BROWSER_ENABLED_KEY = "DAK.mora.rcc.enabled.v1";
const RCC_BROWSER_ALLOWED_EVENTS = new Set(["window.open", "surface.partial", "action.failed"]);

function recordRccBrowserUsage(surfaceId, eventId) {
  if (typeof surfaceId !== "string" || !/^[a-z0-9._-]{1,96}$/i.test(surfaceId)) return;
  if (!RCC_BROWSER_ALLOWED_EVENTS.has(eventId) || surfaceId === "rcc-center") return;
  try {
    if (localStorage.getItem(RCC_BROWSER_ENABLED_KEY) !== "true") return;
    const parsed = JSON.parse(localStorage.getItem(RCC_BROWSER_USAGE_KEY) || "[]");
    const events = Array.isArray(parsed) ? parsed.filter((item) =>
      item && Number.isFinite(item.time) && typeof item.surface === "string" &&
      typeof item.event === "string" && RCC_BROWSER_ALLOWED_EVENTS.has(item.event)
    ) : [];
    const now = Date.now();
    const retained = events.filter((item) => item.time >= now - 30 * 24 * 60 * 60 * 1000);
    retained.push({ time: now, surface: surfaceId, event: eventId });
    localStorage.setItem(RCC_BROWSER_USAGE_KEY, JSON.stringify(retained.slice(-256)));
  } catch {
    // Storage can be unavailable in private browsing; Mora continues without telemetry.
  }
}

function readRccBrowserUsage() {
  try {
    const parsed = JSON.parse(localStorage.getItem(RCC_BROWSER_USAGE_KEY) || "[]");
    const events = Array.isArray(parsed) ? parsed : [];
    const grouped = new Map();
    for (const event of events) {
      if (!event || !Number.isFinite(event.time) || typeof event.surface !== "string" ||
          !RCC_BROWSER_ALLOWED_EVENTS.has(event.event)) continue;
      const row = grouped.get(event.surface) || { surface: event.surface, opens: 0, partial: 0, failed: 0, lastSeen: 0 };
      if (event.event === "window.open") row.opens += 1;
      else if (event.event === "surface.partial") row.partial += 1;
      else if (event.event === "action.failed") row.failed += 1;
      row.lastSeen = Math.max(row.lastSeen, event.time);
      grouped.set(event.surface, row);
    }
    return [...grouped.values()].sort((left, right) =>
      (right.opens * 5 + right.partial * 12 + right.failed * 16) -
      (left.opens * 5 + left.partial * 12 + left.failed * 16)
    );
  } catch {
    return [];
  }
}

function renderRccBrowserCenter(owner) {
  const summary = owner.querySelector("[data-rcc-browser-summary]");
  const list = owner.querySelector("[data-rcc-browser-list]");
  if (!summary || !list) return;
  const rows = readRccBrowserUsage();
  const enabled = (() => {
    try { return localStorage.getItem(RCC_BROWSER_ENABLED_KEY) === "true"; }
    catch { return false; }
  })();
  const total = rows.reduce((sum, row) => sum + row.opens + row.partial + row.failed, 0);
  summary.textContent = (enabled ? "Сбор включён" : "Сбор выключен") +
    " · " + total + " сохранённых сигналов · " + rows.length + " поверхностей · хранение до 30 дней";
  list.replaceChildren();

  if (!rows.length) {
    const empty = document.createElement("p");
    empty.className = "window-copy";
    empty.textContent = enabled
      ? "Пока нет наблюдений. Открывайте приложения Mora как обычно; центр учитывает только ID окон и отметки о частичной поверхности."
      : "Локальный сбор выключен. Включите его здесь, чтобы браузерная Mora начала сохранять только ID приложений и статусы поверхностей.";
    list.appendChild(empty);
    return;
  }

  for (const row of rows.slice(0, 8)) {
    const card = document.createElement("article");
    card.className = "setting-block";
    const title = document.createElement("strong");
    title.textContent = row.surface === "cockos" ? "Управление аудио · Cockos" : row.surface;
    const evidence = document.createElement("span");
    evidence.textContent = "Открытий: " + row.opens + " · частичных поверхностей: " + row.partial + " · ошибок: " + row.failed;
    const recommendation = document.createElement("p");
    recommendation.textContent = row.surface === "cockos"
      ? "Рекомендация: проверить подключение аудиосервиса и нативного Audio Routing, затем отдельно описать безопасные headphone preferences."
      : "Рекомендация: проверить контракт, зависимости и нативную поверхность приложения перед генерацией кода.";
    card.append(title, evidence, recommendation);
    list.appendChild(card);
  }
}

function rccBrowserCenterMarkup() {
  return '<p class="window-kicker">RCC · ЛОКАЛЬНЫЙ АНАЛИЗ</p>' +
    '<h2 class="window-heading">Центр автодостройки</h2>' +
    '<p class="window-copy">Веб-оболочка анализирует только историю открытых приложений и статусы частичных поверхностей в текущем профиле браузера. Никаких клавиш, текстовых полей, документов, путей или аудиоданных.</p>' +
    '<div class="system-notice"><span class="notice-dot"></span><span>Для сборки и подключения модулей без перезапуска откройте отдельное приложение RCC Center в нативной Mora. Веб-оболочка не имеет доступа к компилятору ОС.</span></div>' +
    '<label class="window-copy"><input type="checkbox" data-rcc-browser-consent> Разрешить локальный сбор технических сигналов использования</label>' +
    '<div class="approval-actions"><button class="action-button" data-action="rcc-refresh">Обновить анализ</button><button class="subtle-button" data-action="rcc-clear">Очистить локальную историю</button></div>' +
    '<div class="system-tools-count" data-rcc-browser-summary>Подготовка локальной истории…</div>' +
    '<div data-rcc-browser-list aria-live="polite"></div>' +
    '<p class="window-copy">Языковая матрица Duck и проверка реальных toolchain-компиляторов доступны в нативном окне RCC Center.</p>';
}

function initializeRccBrowserCenter(owner) {
  const consent = owner.querySelector("[data-rcc-browser-consent]");
  if (consent) {
    try { consent.checked = localStorage.getItem(RCC_BROWSER_ENABLED_KEY) === "true"; }
    catch { consent.checked = false; }
  }
  renderRccBrowserCenter(owner);
}

function panelMarkup(appId) {
  switch (appId) {
    case "cockos":
      return '<p class="window-kicker">АУДИОЦЕНТР · ДЕМО</p>' +
        '<h2 class="window-heading">Звук под контролем</h2>' +
        '<div class="control-row"><div class="control-copy"><strong>Системная громкость</strong><span>Общий уровень выхода</span></div><input type="range" min="0" max="100" value="72" data-range="volume"><span class="value-label" data-range-value="volume">72%</span></div>' +
        '<div class="control-row"><div class="control-copy"><strong>Микрофон</strong><span>Входной уровень</span></div><input type="range" min="0" max="100" value="58" data-range="mic"><span class="value-label" data-range-value="mic">58%</span></div>' +
        '<div class="control-row"><div class="control-copy"><strong>Запись</strong><span data-record-status>Готово к записи · 00:00</span></div><button class="action-button" data-action="record"><span class="record-dot"></span><span data-record-label>Начать запись</span></button></div>' +
        '<p class="window-copy">Показатели демонстрационные. Управление реальными аудиоустройствами появится через системный аудиосервис DAK.</p>';
    case "media-studio":
      return mediaStudioPanelMarkup();
    case "kavun":
      return '<p class="window-kicker">ГАЛЕРЕЯ · ДЕМОАЛЬБОМ</p><h2 class="window-heading">Сохранённые моменты</h2>' +
        '<div class="photo-grid">' +
        '<button class="photo-tile" data-photo="Закат над холмами">Закат над холмами</button><button class="photo-tile" data-photo="Лиловый горизонт">Лиловый горизонт</button><button class="photo-tile" data-photo="Тёплый берег">Тёплый берег</button>' +
        '<button class="photo-tile" data-photo="Тихий залив">Тихий залив</button><button class="photo-tile" data-photo="Старый город">Старый город</button><button class="photo-tile" data-photo="Вечерний свет">Вечерний свет</button></div>' +
        '<p class="window-copy" data-photo-status>Выберите плитку, чтобы отметить фотографию.</p>';
    case "kabon":
      return '<p class="window-kicker">ЛИЧНЫЙ БЮДЖЕТ · ДЕМО</p><h2 class="window-heading">Расходы за сегодня</h2>' +
        '<div class="expense-total"><strong>₴ 1 840</strong><span>из ₴ 2 500 · 73,6%</span></div>' +
        '<div class="expense-row"><span>Продукты</span><div class="expense-track"><i style="width:82%"></i></div><strong>₴ 740</strong></div>' +
        '<div class="expense-row"><span>Транспорт</span><div class="expense-track"><i style="width:44%"></i></div><strong>₴ 260</strong></div>' +
        '<div class="expense-row"><span>Кафе</span><div class="expense-track"><i style="width:68%"></i></div><strong>₴ 390</strong></div>' +
        '<div class="expense-row"><span>Покупки</span><div class="expense-track"><i style="width:53%"></i></div><strong>₴ 450</strong></div>' +
        '<p class="window-copy">Все суммы придуманы для демонстрации интерфейса. Банковские счета и платёжные сервисы не подключены.</p>';
    case "gloverty":
      return '<p class="window-kicker">АВТОМАТИЗАЦИЯ · ДЕМО</p><h2 class="window-heading">Сценарии дня</h2>' +
        '<div class="scene-list">' +
        '<div class="scene-row"><span class="scene-symbol">☀</span><div class="scene-copy"><strong>Доброе утро</strong><small>Свет, погода и календарь</small></div><button class="switch" role="switch" aria-checked="true" aria-label="Доброе утро"></button></div>' +
        '<div class="scene-row"><span class="scene-symbol">⌂</span><div class="scene-copy"><strong>Рабочий режим</strong><small>Фокус и уведомления</small></div><button class="switch" role="switch" aria-checked="false" aria-label="Рабочий режим"></button></div>' +
        '<div class="scene-row"><span class="scene-symbol">☾</span><div class="scene-copy"><strong>Тихий вечер</strong><small>Приглушённый свет и звук</small></div><button class="switch" role="switch" aria-checked="false" aria-label="Тихий вечер"></button></div>' +
        '</div><p class="window-copy" data-scene-status>Активен сценарий «Доброе утро». Переключатели меняют только демонстрационное состояние.</p>';
    case "po":
      return '<p class="window-kicker">ОРИЕНТИР · ДЕМО</p><h2 class="window-heading">Компас и направления</h2>' +
        '<div class="compass-layout"><div class="compass-rose"><span class="compass-north">N</span><span class="compass-needle">✦</span></div><div class="compass-details"><strong data-direction>Северо-восток</strong><span data-bearing>Азимут 045°</span><div class="compass-tabs"><button class="compass-tab active" data-direction-tab="Северо-восток" data-bearing-value="045">Северо-восток</button><button class="compass-tab" data-direction-tab="Юго-восток" data-bearing-value="135">Юго-восток</button><button class="compass-tab" data-direction-tab="Юго-запад" data-bearing-value="225">Юго-запад</button><button class="compass-tab" data-direction-tab="Северо-запад" data-bearing-value="315">Северо-запад</button></div></div></div>' +
        '<p class="window-copy">Направления иллюстративные. Геолокация и датчики компаса не используются.</p>';
    case "illidia":
      return '<p class="window-kicker">БИБЛИОТЕКА · ДЕМО</p><h2 class="window-heading">Продолжить приключение</h2>' +
        '<div class="game-list">' +
        '<div class="game-card"><div class="game-top"><strong>Echoes of Aster</strong><span>68%</span></div><div class="progress-track"><i style="width:68%"></i></div><div class="game-bottom"><span>Последняя игра: вчера</span><span>Глава 08</span></div></div>' +
        '<div class="game-card"><div class="game-top"><strong>Moonfall Keep</strong><span>34%</span></div><div class="progress-track"><i style="width:34%"></i></div><div class="game-bottom"><span>Сохранение найдено</span><span>Глава 03</span></div></div>' +
        '<div class="game-card"><div class="game-top"><strong>Wild Meridian</strong><span>12%</span></div><div class="progress-track"><i style="width:12%"></i></div><div class="game-bottom"><span>Новое приключение</span><span>Глава 01</span></div></div>' +
        '</div><div class="control-row"><div class="control-copy"><strong>Игровой режим</strong><span>Профиль производительности (демо)</span></div><button class="action-button" data-action="game-mode">Включить</button></div>';
    case "unify":
      return '<p class="window-kicker">ПОДКЛЮЧЕНИЯ · ДЕМО</p><h2 class="window-heading">Ваши устройства</h2>' +
        '<div class="device-list">' +
        '<div class="device-row"><span class="device-symbol">▣</span><div class="device-copy"><strong>Ноутбук DAK</strong><span>Основное устройство · Wi-Fi</span></div><span class="device-state">ONLINE</span></div>' +
        '<div class="device-row"><span class="device-symbol">♫</span><div class="device-copy"><strong>Беспроводные наушники</strong><span>Аудио · Bluetooth</span></div><button class="switch" role="switch" aria-checked="true" aria-label="Беспроводные наушники"></button></div>' +
        '<div class="device-row"><span class="device-symbol">⌘</span><div class="device-copy"><strong>Геймпад</strong><span>Игровой контроллер · Bluetooth</span></div><button class="switch" role="switch" aria-checked="false" aria-label="Геймпад"></button></div>' +
        '<div class="device-row"><span class="device-symbol">▤</span><div class="device-copy"><strong>Внешний дисплей</strong><span>Экран · HDMI</span></div><button class="switch" role="switch" aria-checked="true" aria-label="Внешний дисплей"></button></div>' +
        '</div><p class="window-copy" data-device-status>Подключённые устройства показаны условно. Сканирование оборудования не выполняется.</p>';
    case "mora-boost":
      return '<p class="window-kicker">MORA BOOST · OPLAGUE GAMING LAB</p>' +
        '<h2 class="window-heading">Игровая производительность под контролем</h2>' +
        '<div class="system-notice"><span class="notice-dot"></span><span>Здесь собраны реальные локальные измерения OPlague. DAK остаётся единым рабочим столом, но браузер не притворяется драйвером или аппаратным брокером.</span></div>' +
        '<div class="setting-block"><strong>Точное состояние оборудования</strong><span>Полные PCI/USB PnP ID, SUBSYS, REV, INF и версии драйверов; локальный SHA-256 отпечаток и атомарный снимок перед изменениями.</span></div>' +
        '<div class="setting-block"><strong>Обратимый игровой сеанс</strong><span>Нативный OPlague после подтверждения временно включает штатный план питания Windows и восстанавливает прежний, если он не менялся извне.</span></div>' +
        '<div class="setting-block"><strong>Телеметрия и стабильность</strong><span>NVIDIA nvidia-smi: температура, загрузка, VRAM, мощность и частоты; Windows WHEA/Display 4101; CSV frametime, средний FPS, 1%/0.1% low и p99.</span></div>' +
        '<div class="setting-block"><strong>Проверенные профили</strong><span>Локальный кэш только подтверждённых профилей по точной связке «игра + железо + версия драйвера». Деградация бенчмарка вызывает guarded restore плана питания.</span></div>' +
        '<div class="system-notice warning"><span class="notice-dot"></span><span>Прямой доступ DAK к PCI/GPU, установке драйверов, реестру, BIOS, IRQ/MSI, службам и сетевому стеку не включён. Нативный IPC DAK пока описан контрактом, но не реализован.</span></div>' +
        '<div class="approval-actions">' +
        '<a class="action-button" href="https://github.com/Ivan-VHS/OPlague" target="_blank" rel="noopener noreferrer">Открыть OPlague ↗</a>' +
        '<a class="subtle-button" href="https://github.com/Ivan-VHS/OPlague/blob/main/docs/GAMING_PERFORMANCE_WORKBENCH.md" target="_blank" rel="noopener noreferrer">Документация ↗</a>' +
        '</div>' +
        '<p class="window-copy">Сама браузерная панель не меняет настройки компьютера. Для снимка, телеметрии и игрового режима откройте нативное Windows-приложение OPlague.</p>';
    case "desktop":
      return '<p class="window-kicker">DAK DESKTOP · НАТИВНЫЙ ИНСТРУМЕНТ</p>' +
        '<h2 class="window-heading">Рабочее пространство под контролем</h2>' +
        '<p class="window-copy">DAK остаётся графической оболочкой. Настоящая диагностика и управление пользовательской автозагрузкой выполняются отдельным приложением DAK Desktop на стороне DAK, а не браузерным JavaScript.</p>' +
        '<div class="setting-block"><strong>Нативное приложение</strong><span>Аудит файлов, пользовательской автозагрузки и процессов.</span></div>' +
        '<div class="setting-block"><strong>Команда запуска</strong><span>Откройте терминал установленной среды DAK и выполните: <code>DAK desktop gui</code>.</span></div>' +
        '<div class="setting-block"><strong>Безопасная организация</strong><span>Перенос выбранных файлов в Inbox без удаления и перезаписи; операции выполняются после подтверждения.</span></div>' +
        '<div class="setting-block"><strong>Автозагрузка</strong><span>Только текущий пользователь; отключение можно восстановить.</span></div>' +
        '<p class="window-copy">Браузерная DAK показывает только точку входа. Она не изображает системный монитор, оконный менеджер или привилегированный доступ.</p>';
    case "mora-commons":
      return commonsPanelMarkup();
    case "dak-system":
      return dakSystemPanelMarkup();
    case "mora-ai":
      return '<p class="window-kicker">MORA INTENT ENGINE · ЛОКАЛЬНЫЙ РЕЖИМ</p>' +
        '<h2 class="window-heading">Сформулируйте задачу</h2>' +
        '<div class="system-notice"><span class="notice-dot"></span><span>Локальные сценарии доступны. Внешняя модель и NPU не подключены.</span></div>' +
        '<form class="intent-form" data-intent-form><label for="mora-intent-input">Что нужно сделать?</label>' +
        '<div class="intent-input-row"><input id="mora-intent-input" data-intent-input maxlength="320" placeholder="Например: включи фокус и экономию энергии" autocomplete="off">' +
        '<button class="action-button" type="submit">Подготовить план</button></div></form>' +
        '<div class="intent-status" data-intent-status>Агент распознаёт только ограниченный список безопасных локальных действий.</div>' +
        '<div class="intent-preview" data-intent-preview hidden><p class="window-kicker">ПЛАН НА ПРОВЕРКУ</p><ol data-intent-steps></ol>' +
        '<div class="approval-actions"><button class="action-button" data-action="approve-intent">Подтвердить план</button>' +
        '<button class="subtle-button" data-action="deny-intent">Отклонить</button></div></div>' +
        '<p class="window-copy">Подтверждение обязательно. Агент не исполняет shell-команды, не меняет системные файлы и не отправляет запросы в сеть.</p>';
    case "sestem":
      return "<p class=\"window-kicker\">MORA SYSTEM ATLAS · COMPONENT FABRIC V1</p>\n<h2 class=\"window-heading\">Система как единая карта</h2>\n<p class=\"window-copy\">Один реестр, семь архитектурных слоёв, видимые зависимости и честная зрелость каждого узла. Выберите компонент — увидите, что он использует и что от него зависит.</p>\n<section class=\"atlas-shell\" data-system-atlas>\n  <div class=\"atlas-summary\" data-atlas-summary aria-live=\"polite\">\n    <div class=\"atlas-summary-card\"><strong>—</strong><span>компонентов</span></div>\n    <div class=\"atlas-summary-card\"><strong>—</strong><span>слоёв системы</span></div>\n    <div class=\"atlas-summary-card\"><strong>—</strong><span>связей-зависимостей</span></div>\n    <div class=\"atlas-summary-card\"><strong>—</strong><span>внешних workbench</span></div>\n  </div>\n  <div class=\"atlas-toolbar\">\n    <label><span>Поиск компонентов</span><input type=\"search\" data-atlas-search maxlength=\"120\" placeholder=\"Имя, ID, контракт, capability…\"></label>\n    <label><span>Архитектурный слой</span><select data-atlas-layer><option value=\"all\">Все слои</option></select></label>\n    <label><span>Зрелость каталога</span><select data-atlas-status>\n      <option value=\"all\">Любой статус</option>\n      <option value=\"implemented\">implemented</option>\n      <option value=\"partial\">partial</option>\n      <option value=\"specified\">specified</option>\n      <option value=\"source-pinned\">source-pinned</option>\n    </select></label>\n    <button type=\"button\" data-atlas-reset>Сбросить</button>\n  </div>\n  <div class=\"atlas-notice\" data-atlas-notice role=\"status\">Проверка канонического реестра Component Fabric…</div>\n  <div class=\"atlas-workspace\">\n    <div class=\"atlas-graph\" data-atlas-graph aria-label=\"Архитектурные слои и компоненты\"></div>\n    <aside class=\"atlas-inspector\" data-atlas-inspector aria-label=\"Инспектор компонента\">\n      <p class=\"atlas-empty\">Загрузка инспектора…</p>\n    </aside>\n  </div>\n  <section class=\"atlas-plan-wrap\" aria-label=\"План зависимостей\">\n    <div class=\"atlas-plan-head\"><h3>Маршрут интеграции</h3><button type=\"button\" data-atlas-build-plan>Построить порядок зависимостей</button></div>\n    <div data-atlas-plan aria-live=\"polite\"><p class=\"atlas-plan-empty\">План ещё не построен.</p></div>\n  </section>\n  <p class=\"window-copy\">Реестр и план — только описание архитектуры. Live-телеметрия ядра и процессов не подключена; сборка, загрузка и запуск отсюда невозможны.</p>\n</section>";
    case "system-tools":
      return '<p class="window-kicker">DUCK KERNEL · SYSTEM TOOL CATALOG</p>' +
        '<h2 class="window-heading">3 системные программы Duck</h2>' +
        '<p class="window-copy">Единый каталог Reaper с доказательствами нативной зрелости. Просмотр доступен; выполнение команд из браузерной оболочки отключено.</p>' +
        '<div class="system-tools-summary" data-system-tools-summary><div><strong>3</strong><span>в каталоге</span></div><div><strong>0</strong><span>live DABI64</span></div><div><strong>—</strong><span>native evidence</span></div></div>' +
        '<div class="system-tools-notice" data-system-tools-notice>Загрузка каталога и evidence…</div>' +
        '<div class="system-tools-filters"><input type="search" data-system-tools-search maxlength="120" placeholder="Поиск по ID, имени, capability…"><select data-system-tools-domain aria-label="Фильтр домена"><option value="all">Все домены</option></select></div>' +
        '<div class="system-tools-count" data-system-tools-count>Ожидание реестра…</div>' +
        '<div class="system-tools-list" data-system-tools-list aria-live="polite"></div>' +
        '<div class="system-tools-provider-list" data-system-tools-providers></div>' +
        '<p class="window-copy">CTest target настроен — это описание конфигурации теста, а не заявление о его успешном прохождении. Исполнение включается только после регистрации kernel-owned DABI64 handler.</p>';
    case "security":
      return '<p class="window-kicker">SENTINEL · МОДЕЛЬ ДОВЕРИЯ</p><h2 class="window-heading">Доступы и изоляция</h2>' +
        '<div class="security-summary"><strong>По умолчанию — запрет</strong><span>Каждое право должно быть запрошено отдельно.</span></div>' +
        capabilityRow("microphone", "Микрофон", "Для приложений, которым нужен аудиоввод") +
        capabilityRow("camera", "Камера", "Для фото, видео и конференций") +
        capabilityRow("location", "Геолокация", "Только при явном разрешении") +
        capabilityRow("files", "Личные файлы", "Доступ к выбранным папкам и документам") +
        capabilityRow("network", "Сеть", "Исходящие соединения приложений") +
        capabilityRow("clipboard", "Буфер обмена", "Чтение и запись скопированного содержимого") +
        '<div class="system-notice warning"><span class="notice-dot"></span><span>Это сохранённые предпочтения оболочки. Нативный capability broker и реальные песочницы ещё не подключены.</span></div>' +
        '<p class="window-copy">Профиль не выдаёт разрешения процессам браузера и не заменяет системную защиту.</p>';
    case "updates":
      return '<p class="window-kicker">RESTORE · ВОССТАНОВЛЕНИЕ</p><h2 class="window-heading">Обновления без сюрпризов</h2>' +
        '<div class="update-state"><span class="state-mark">↶</span><div><strong>Системный updater не подключён</strong><span>Атомарные A/B-образы и откат — целевая архитектура DAK.</span></div></div>' +
        '<div class="recovery-card"><strong>Точка восстановления DAK</strong><span data-recovery-status>' + recoveryStatus() + '</span>' +
        '<div class="approval-actions"><button class="action-button" data-action="save-recovery">Сохранить профиль</button>' +
        '<button class="subtle-button" data-action="restore-recovery">Восстановить</button></div></div>' +
        '<button class="wide-action" data-action="preview-update">Проверить план обновления</button>' +
        '<div class="intent-status" data-update-preview>Проверка только сформирует локальный план. Скачивания и установки не будет.</div>' +
        '<p class="window-copy">Сейчас сохраняются только настройки DAK в локальном хранилище браузера — не раздел ОС, приложения или пользовательские файлы.</p>';
    case "runtime":
      return '<p class="window-kicker">BRIDGE · WINDOWS COMPATIBILITY</p><h2 class="window-heading">Совместимость Windows-приложений</h2>' +
        '<p class="window-copy">Bridge проверяет выбранные EXE/DLL локально. В DAK доступна быстрая проверка заголовка; расширенный PE-анализ, список импортируемых DLL, профили приложений и диагностика доступны через инструменты DAK CLI.</p>' +
        '<label class="file-picker">Проверить EXE или DLL<input type="file" data-executable-file accept=".exe,.dll"></label>' +
        '<div class="inspection-report" data-runtime-report>Файл ещё не выбран.</div>' +
        '<div class="setting-block"><strong>Инструменты DAK</strong><span>После установки пакета DAK-build-tools в среде разработки:</span>' +
        '<div class="system-notice"><span class="notice-dot"></span><span>DAK inspect-pe ./game.exe — заголовки PE32/PE32+, секции и импортируемые DLL</span></div>' +
        '<div class="system-notice"><span class="notice-dot"></span><span>DAK prefix-create ./prefixes game --architecture x86_64 — отдельный профиль игры</span></div>' +
        '<div class="system-notice"><span class="notice-dot"></span><span>DAK compat-diagnose ./game.exe --prefix ./prefixes/game — поиск отсутствующих DLL</span></div>' +
        '<div class="system-notice"><span class="notice-dot"></span><span>DAK compat-plan ./game.exe --prefix ./prefixes/game — отчёт о блокерах запуска</span></div>' +
        '<div class="system-notice"><span class="notice-dot"></span><span>DAK bridge runtimes — поиск Wine, Proton, CrossOver, Bottles, Box64 и QEMU без запуска этих программ</span></div>' +
        '<div class="system-notice"><span class="notice-dot"></span><span>DAK bridge plan ./game.exe --purpose game --compat-data PATH — подготовка структуры команды Proton без её выполнения</span></div></div>' +
        '<div class="system-notice warning"><span class="notice-dot"></span><span>Реальный запуск EXE пока заблокирован: в DAK ещё нет NT process manager, Win32 API runtime и DirectX/Vulkan backend. Автозагрузка DLL, драйверов и обход античитов не выполняются.</span></div>' +
        '<p class="window-copy">Создание профиля пока формирует только изолированную структуру и manifest. Это фундамент совместимости, а не готовая замена Wine.</p>';
    case "workspace":
      return '<p class="window-kicker">CONTROL · WORKSPACE</p><h2 class="window-heading">' + (currentLocale === "zh-CN" ? "DAK 工作空间" : "Рабочая среда DAK") + '</h2>' +
        '<div class="setting-block"><strong>' + (currentLocale === "zh-CN" ? "界面语言" : "Язык интерфейса") + '</strong><span>' + (currentLocale === "zh-CN" ? "独立的简体中文（普通话）或俄语界面配置。" : "Отдельная настройка русского или упрощённого китайского интерфейса.") + '</span>' +
        '<select class="locale-select" data-locale-select aria-label="Interface language"><option value="ru-RU"' + (currentLocale === "ru-RU" ? " selected" : "") + '>Русский</option><option value="zh-CN"' + (currentLocale === "zh-CN" ? " selected" : "") + '>简体中文（普通话）</option></select></div>' +
        '<div class="setting-block"><strong>' + (currentLocale === "zh-CN" ? "资源配置" : "Профиль ресурсов") + '</strong><span>' + (currentLocale === "zh-CN" ? "仅调整桌面偏好，不控制内核调度。" : "Локальная настройка оболочки, не планировщик ядра") + '</span>' +
        '<div class="profile-options">' + profileButton("saver", currentLocale === "zh-CN" ? "节能" : "Экономия") + profileButton("balanced", currentLocale === "zh-CN" ? "均衡" : "Баланс") + profileButton("performance", currentLocale === "zh-CN" ? "性能" : "Производительность") + '</div></div>' +
        '<div class="permission-row"><div class="permission-copy"><strong>' + (currentLocale === "zh-CN" ? "专注模式" : "Режим фокуса") + '</strong><span>' + (currentLocale === "zh-CN" ? "弱化次要界面元素" : "Приглушить второстепенные элементы оболочки") + '</span></div><button class="permission-toggle" data-setting="focusMode" aria-pressed="' + String(preferences.focusMode) + '">' + (preferences.focusMode ? (currentLocale === "zh-CN" ? "已开启" : "Включено") : (currentLocale === "zh-CN" ? "已关闭" : "Выключено")) + '</button></div>' +
        '<div class="permission-row"><div class="permission-copy"><strong>' + (currentLocale === "zh-CN" ? "减少动态效果" : "Снижение движения") + '</strong><span>' + (currentLocale === "zh-CN" ? "减少装饰性过渡和移动" : "Убрать декоративные переходы и перемещения") + '</span></div><button class="permission-toggle" data-setting="reducedMotion" aria-pressed="' + String(preferences.appearance.reducedMotion) + '">' + (preferences.appearance.reducedMotion ? (currentLocale === "zh-CN" ? "已开启" : "Включено") : (currentLocale === "zh-CN" ? "已关闭" : "Выключено")) + '</button></div>' +
        '<div class="system-notice"><span class="notice-dot"></span><span>' + (currentLocale === "zh-CN" ? "自适应布局和无障碍偏好在桌面外壳中生效。硬件配置、VRR 与 NPU 调度仍需原生系统服务。" : "Адаптивная сетка и настройки доступности работают в оболочке. Аппаратные профили, VRR и NPU-планирование требуют native services.") + '</span></div>' +
        cursorStudioMarkup() +
        '<p class="window-copy">' + (currentLocale === "zh-CN" ? "设置保存在当前浏览器配置中。" : "Настройки хранятся локально в профиле браузера и могут быть сброшены очисткой данных сайта.") + '</p>';
    case "red-sparrow":
      return redSparrowPanelMarkup();
    case "provenance":
      return '<p class="window-kicker">PROOF · FILE ORIGIN</p><h2 class="window-heading">Проверка файла</h2>' +
        '<p class="window-copy">SHA-256 вычисляется локально в браузере. Это помогает сравнить контрольные суммы, но не подтверждает автора или подлинность содержимого.</p>' +
        '<label class="file-picker">Выбрать файл для проверки<input type="file" data-provenance-file></label>' +
        '<div class="inspection-report" data-provenance-report>Файл ещё не выбран.</div>' +
        '<div class="system-notice warning"><span class="notice-dot"></span><span>Проверка подписей и C2PA provenance manifest пока не реализована. Не считайте хеш криптографическим подтверждением происхождения.</span></div>';
    case "reaper-workbench":
      return federatedProjectPanel("reaper");
    case "pytyliki-workbench":
      return federatedProjectPanel("pytyliki");
    case "oplague-workbench":
      return federatedProjectPanel("oplague");
    case "ventusample-workbench":
      return federatedProjectPanel("ventusample");
    case "kaskad-k3-workbench":
      return portfolioProjectPanel("kaskad-k3");
    case "kaskad-research-workbench":
      return portfolioProjectPanel("kaskad-research");
    case "sam-workbench":
      return portfolioProjectPanel("sam");
    case "potreby-workbench":
      return portfolioProjectPanel("potreby");
    case "dind-workbench":
      return portfolioProjectPanel("dind");
    case "kungen-workbench":
      return portfolioProjectPanel("kungen");
    case "noi-workbench":
      return portfolioProjectPanel("noi");
    case "builder-upt-workbench":
      return portfolioProjectPanel("builder-upt");
    default:
      return '<h2 class="window-heading">Приложение не найдено</h2>';
  }
}

function portfolioProjectPanel(projectId) {
  const projects = {
    "kaskad-k3": {
      directory: "Pytyliki", name: "Kaskad K3", kind: "ТОЧНАЯ АРИФМЕТИКА",
      summary: "Ограниченный вычислительный модуль K3: позиционная система radix-1000, точные целочисленные операции и проверяемые результаты.",
      boundary: "User-space calculator. Диапазон и точность ограничены контрактом; вычисление конечного случая не заменяет математическое доказательство.",
      readme: "docs/KASKAD_K3_BOUNDED_NATIVE_V1.md", license: "LICENSE"
    },
    "kaskad-research": {
      directory: "Kaskad", name: "Kaskad Research", kind: "МАТЕМАТИЧЕСКАЯ ЛАБОРАТОРИЯ",
      summary: "Единая исследовательская библиотека K3: определения, утверждения, доказательства, контрпримеры и воспроизводимые вычисления.",
      boundary: "Научные источники остаются авторитетными и read-only. Гипотезы, конечные вычисления и доказанные результаты не смешиваются.",
      readme: "README.md", license: "LICENSE"
    },
    sam: {
      directory: "SAM", name: "SAM", kind: "SAFE AUTO-MERGE CONTROL PLANE",
      summary: "Проверка готовности pull request, планирование очередей, объяснимые решения и сверка реального состояния GitHub.",
      boundary: "Средство разработки и сопровождения репозиториев. Не является службой ядра Duck; доступ GitHub предоставляется только отдельному разрешённому host-адаптеру.",
      readme: "README.md", license: "LICENSE"
    },
    potreby: {
      directory: "Potreby", name: "Potreby", kind: "NATIVE FIGHTING GAME",
      summary: "Игровой модуль с боевой симуляцией, персонажами, визуальными атласами, данными раундов и проверкой ресурсов.",
      boundary: "Обычное непривилегированное приложение. Запуск выполняется через Illidia после явного подтверждения; автозапуск из оболочки запрещён.",
      readme: "README.md", license: "LICENSE"
    },
    dind: {
      directory: "DIND", name: "DIND", kind: "AI FILM & ANIMATION STUDIO",
      summary: "Производственный контур для сценария, раскадровки, моделей персонажей, ключевых кадров, анимации, композитинга и мастер-проверок.",
      boundary: "Планирование work-order не означает выполненный рендер. Модели, inference и рендер-провайдеры требуют отдельного подтверждённого host-адаптера.",
      readme: "README.md", license: "LICENSE.rpr"
    },
    kungen: {
      directory: "Kungen", name: "Kungen", kind: "KARATE KNOWLEDGE LIBRARY",
      summary: "Структурированная учебная библиотека: curriculum, kihon, kata, bunkai, kumite, техника, заметки и офлайн-справочник.",
      boundary: "Образовательный материал, а не орган сертификации или замена квалифицированному инструктору.",
      readme: "README.md", license: "LICENSE"
    },
    noi: {
      directory: "Noi", name: "Noi", kind: "OFFLINE VIDEO WORKBENCH",
      summary: "Локальное воспроизведение видео, очередь, покадровая навигация, цветокоррекция, LUT, профили оптики и инструменты изображения.",
      boundary: "Пользовательский медиаплеер. Производственный звук и DSP остаются исключительно в VentuSample.",
      readme: "README.md", license: "LICENSE"
    },
    "builder-upt": {
      directory: "Builder-UPT", name: "Builder-UPT", kind: "BUILD & DELIVERY FOUNDRY",
      summary: "Поиск проектов и toolchain, детерминированный граф сборки, проверка зависимостей, receipts, верификация артефактов и упаковка.",
      boundary: "Команды сборки выполняются только локальным host-адаптером после явного подтверждения. Открытие панели не запускает компиляторы и скрипты.",
      readme: "README.md", license: "LICENSE"
    }
  };
  const project = projects[projectId];
  if (!project) return '<h2 class="window-heading">Workbench not found</h2>';
  const base = "../source-portfolio/" + project.directory + "/";
  return '<p class="window-kicker">' + project.kind + '</p>' +
    '<h2 class="window-heading">' + project.name + '</h2>' +
    '<p class="window-copy">' + project.summary + '</p>' +
    '<div class="system-notice"><span class="notice-dot"></span><span>' + project.boundary + '</span></div>' +
    '<div class="setting-block"><strong>Встроено в единое приложение DAK</strong><span>Исходный проект, документация, тесты и лицензия хранятся в отдельном пространстве внутри одного репозитория DAK. Все разделы открываются из Mora; отдельная оболочка не запускается.</span></div>' +
    '<div class="approval-actions"><a class="action-button" href="' + base + project.readme + '" target="_blank" rel="noopener">Открыть документацию</a>' +
    '<a class="subtle-button" href="' + base + project.license + '" target="_blank" rel="noopener">Лицензия</a></div>' +
    '<p class="window-copy">Статус: исходный код закреплён на точном upstream-коммите. Эта панель не заявляет о готовности нативного backend и не выполняет импортированный код.</p>';
}

function redSparrowPanelMarkup() {
  if (currentLocale === "zh-Hans") {
    return '<div class="red-sparrow-panel"><p class="window-kicker">赤雀 · CHÌQUÈ · WUXIA WORKSHOP</p>' +
      '<h2 class="window-heading">赤雀 · 红色雀鸟</h2>' +
      '<p class="window-copy">原创银幕武侠与安全动作编排工作室：融合手工艺的精准、雀鸟般的轻盈、翡翠梦魇的视觉隐喻与 UK Grime 节奏。</p>' +
      '<div class="red-sparrow-hero"><span>赤雀</span><strong>手艺的精确 · 翅膀的轻盈 · 梦魇的低语</strong><small>原创创作设定，不是历史武术流派，也不是现实格斗教程。</small></div>' +
      '<div class="red-sparrow-grid"><article><small>01 · 工艺</small><h3>静而准确</h3><p>观察、整理、修复与专注。角色的气质来自耐心和克制。</p></article>' +
      '<article><small>02 · 武侠</small><h3>轻而有形</h3><p>清晰轮廓、斜线构图、节奏停顿、转身与非接触式银幕动作。</p></article>' +
      '<article><small>03 · 梦魇</small><h3>翡翠与绯红</h3><p>腐化树根、深红雾、裂纹反射与不可靠的影子作为视觉隐喻。</p></article>' +
      '<article><small>04 · 声音</small><h3>UK Grime</h3><p>重低音、切分鼓组、短暂停顿、快速段落与中国传统打击乐音色。</p></article></div>' +
      '<div class="red-sparrow-note-wrap"><label for="red-sparrow-note">本地创作笔记</label><textarea id="red-sparrow-note" data-red-sparrow-note maxlength="6000" placeholder="记录角色、场景、镜头、音乐与世界观……"></textarea>' +
      '<div class="red-sparrow-actions"><button class="action-button" data-action="save-red-sparrow" type="button">保存到本机</button><span data-red-sparrow-status role="status" aria-live="polite">笔记仅保存在本机。</span></div></div>' +
      '<p class="window-copy">不提供真实伤害技巧、危险武器操作或攻击要害的指导。跌倒、接触与道具动作须由合格特技指导设计和排练。</p></div>';
  }
  return '<div class="red-sparrow-panel"><p class="window-kicker">赤雀 · CHÌQUÈ · WUXIA WORKSHOP</p>' +
    '<h2 class="window-heading">Красный воробей</h2>' +
    '<p class="window-copy">Оригинальная лаборатория экранного Wuxia и безопасной постановочной хореографии: ремесленная точность, лёгкость воробья, метафизика Изумрудного Кошмара и ритмика UK Grime.</p>' +
    '<div class="red-sparrow-hero"><span>赤雀</span><strong>Точность ремесла · Лёгкость крыла · Багровый шёпот Кошмара</strong><small>Авторская концепция, не историческая школа ушу и не руководство по реальной драке.</small></div>' +
    '<div class="red-sparrow-grid"><article><small>01 · РЕМЕСЛО</small><h3>Спокойная точность</h3><p>Наблюдение, порядок, починка, внимание к материалу и ясность жеста.</p></article>' +
    '<article><small>02 · WUXIA</small><h3>Лёгкая выразительность</h3><p>Чистый силуэт, диагонали, паузы, повороты и бесконтактная экранная пластика.</p></article>' +
    '<article><small>03 · КОШМАР</small><h3>Изумруд и багрянец</h3><p>Искажённые корни, тёмный туман, трещины отражений и ненадёжные тени как метафоры.</p></article>' +
    '<article><small>04 · ЗВУК</small><h3>UK Grime</h3><p>Тяжёлый саб, синкопированные барабаны, стопы, быстрые фрагменты и китайская перкуссия.</p></article></div>' +
    '<div class="red-sparrow-note-wrap"><label for="red-sparrow-note">Локальные творческие заметки</label><textarea id="red-sparrow-note" data-red-sparrow-note maxlength="6000" placeholder="Персонажи, сцены, камера, музыка и мир…"></textarea>' +
    '<div class="red-sparrow-actions"><button class="action-button" data-action="save-red-sparrow" type="button">Сохранить локально</button><span data-red-sparrow-status role="status" aria-live="polite">Заметки остаются в локальном профиле браузера.</span></div></div>' +
    '<p class="window-copy">Без инструкций по причинению травм, применению реального оружия или поражению уязвимых зон. Контакт, падения и реквизит проектируются квалифицированным постановщиком трюков.</p></div>';
}

async function initRedSparrowPanel(appWindow) {
  const input = appWindow.querySelector("[data-red-sparrow-note]");
  const status = appWindow.querySelector("[data-red-sparrow-status]");
  if (!input || !status) return;
  input.addEventListener("input", () => { input.dataset.dirty = "true"; }, { once: true });
  try {
    const saved = await readLocalDocument("red-sparrow.notes");
    if (!input.dataset.dirty && saved && typeof saved.text === "string") input.value = saved.text.slice(0, 6000);
  } catch {
    status.textContent = currentLocale === "zh-Hans"
      ? "本地存储不可用，请先复制重要内容。"
      : "Локальное хранилище недоступно; скопируйте важный текст перед закрытием.";
  }
}


function dakSystemEscape(value) {
  return String(value ?? "").replace(/[&<>"']/g, (character) => ({
    "&":"&amp;", "<":"&lt;", ">":"&gt;", '"':"&quot;", "'":"&#39;"
  })[character]);
}

function dakSystemPanelMarkup() {
  return '<div class="dak-system-home">' +
    '<div class="dak-system-hero"><span class="window-kicker">DAK OS / MORA SYSTEM CENTER</span>' +
    '<h2>Одна система. Единая точка управления.</h2>' +
    '<p>Системные инструменты и проекты экосистемы собраны в одном приложении. Разделы открываются внутри этого окна; внешние проекты остаются отдельными пользовательскими компонентами и запускаются только по явному действию.</p>' +
    '<div class="system-notice"><span class="notice-dot"></span><span>Каталог модулей не является доказательством готовности ядра, драйверов или внешних бинарных файлов.</span></div></div>' +
    '<div class="dak-system-toolbar"><input type="search" maxlength="100" data-dak-system-search placeholder="Найти раздел, проект или инструмент…" aria-label="Поиск разделов DAK System">' +
    '<span class="dak-system-state" data-dak-system-count>Загрузка каталога…</span></div>' +
    '<div data-dak-system-content aria-live="polite"><div class="system-notice">Читаю локальный реестр модулей DAK System…</div></div>' +
    '<p class="window-copy">Все действия остаются в пользовательском контексте. Нет автоматического запуска, произвольного shell или неявного повышения привилегий.</p></div>';
}

async function initializeDakSystemPanel(appWindow) {
  const content = appWindow.querySelector("[data-dak-system-content]");
  const search = appWindow.querySelector("[data-dak-system-search]");
  const count = appWindow.querySelector("[data-dak-system-count]");
  if (!content || !search || !count) return;
  try {
    if (!dakSystemRegistry) {
      const response = await fetch("./system-modules.v1.json", { cache: "no-store" });
      if (!response.ok) throw new Error("HTTP " + response.status);
      const registry = await response.json();
      if (registry.schema !== "dak.mora.system-modules.v1" ||
          registry.version !== 1 || !Array.isArray(registry.sections) ||
          !Array.isArray(registry.modules) || registry.modules.length > 64) {
        throw new Error("Неподдерживаемая схема реестра модулей.");
      }
      dakSystemRegistry = registry;
    }
    const render = () => {
      const query = search.value.trim().toLocaleLowerCase("ru-RU");
      let visible = 0;
      const groups = [];
      for (const section of dakSystemRegistry.sections) {
        const entries = dakSystemRegistry.modules.filter((module) =>
          module.section === section.id &&
          (!query || [module.name, module.description, module.repository, module.status_note]
            .filter(Boolean).join(" ").toLocaleLowerCase("ru-RU").includes(query))
        );
        if (!entries.length) continue;
        visible += entries.length;
        groups.push('<section class="dak-system-section"><h3>' +
          dakSystemEscape(section.name) + '</h3><div class="dak-system-grid">' +
          entries.map((module) => '<button class="dak-system-module" type="button" data-system-module="' +
            dakSystemEscape(module.id) + '"><strong>' + dakSystemEscape(module.name) +
            '</strong><small>' + dakSystemEscape(module.description) +
            '</small><span class="dak-system-state">' + dakSystemEscape(module.maturity) +
            '</span></button>').join("") + '</div></section>');
      }
      content.innerHTML = groups.join("") || '<div class="system-notice">Ничего не найдено.</div>';
      count.textContent = visible + " внутренних модулей";
    };
    search.addEventListener("input", render);
    render();
  } catch (error) {
    count.textContent = "Реестр недоступен";
    content.innerHTML = '<div class="system-notice warning">Не удалось прочитать локальный каталог: ' +
      dakSystemEscape(error instanceof Error ? error.message : "неизвестная ошибка") +
      '</div><p class="window-copy">Остальные функции не запускаются автоматически.</p>';
  }
}

function findDakSystemPanelWindow(moduleId) {
  const standalone = windowLayer.querySelector('[data-window="' + moduleId + '"]');
  if (standalone) return standalone;
  return Array.from(windowLayer.querySelectorAll('[data-window="dak-system"]'))
    .find((item) => item.dataset.activeModule === moduleId) || null;
}

function initializeDakSystemModulePanel(appWindow, moduleId) {
  if (moduleId === "mora-commons") initializeCommonsPanel(appWindow);
  if (moduleId === "system-tools") initializeSystemToolsPanel(appWindow);
  if (moduleId === "red-sparrow") initRedSparrowPanel(appWindow);
}

function renderDakSystemModule(appWindow, module) {
  if (!appWindow || !module) return;
  const body = appWindow.querySelector(".window-body");
  if (!body) return;
  const moduleId = module.panel_id || module.id;
  appWindow.dataset.activeModule = moduleId;
  const back = '<button class="dak-system-back" type="button" data-system-home>← DAK System</button>';
  if (module.panel_id && appDefinitions[module.panel_id]) {
    body.innerHTML = back + panelMarkup(module.panel_id);
    initializeDakSystemModulePanel(appWindow, module.panel_id);
    return;
  }
  const url = module.repository_url
    ? '<p><a href="' + dakSystemEscape(module.repository_url) + '" target="_blank" rel="noopener noreferrer">Открыть репозиторий ' + dakSystemEscape(module.repository || "") + ' ↗</a></p>'
    : "";
  body.innerHTML = back + '<div class="dak-system-detail"><span class="window-kicker">' +
    dakSystemEscape(module.maturity || "UNCLASSIFIED") +
    '</span><h2 class="window-heading">' + dakSystemEscape(module.name) + '</h2><p>' +
    dakSystemEscape(module.description) + '</p><div class="system-notice warning">' +
    dakSystemEscape(module.status_note || "Нет подтверждённого исполняемого адаптера.") +
    '</div>' + url +
    '<p class="window-copy">Этот модуль отображается в DAK System как интеграционная точка. Каталожная запись или ссылка не означает, что приложение собрано или установлено.</p></div>';
}

function updateClock() {
  const now = new Date();
  const locale = currentLocale || "ru-RU";
  const time = new Intl.DateTimeFormat(locale, { hour: "2-digit", minute: "2-digit" }).format(now);
  const date = new Intl.DateTimeFormat(locale, { weekday: "long", day: "numeric", month: "long", year: "numeric" }).format(now);
  document.getElementById("hero-clock").textContent = time;
  document.getElementById("status-time").textContent = time;
  document.getElementById("hero-date").textContent = currentLocale === "zh-Hans" ? date : date.charAt(0).toLocaleUpperCase(locale) + date.slice(1);
}

function showToast(message) {
  toastElement.textContent = message;
  toastElement.classList.add("visible");
  window.clearTimeout(toastTimeout);
  toastTimeout = window.setTimeout(() => toastElement.classList.remove("visible"), 2200);
}

function updateActiveApp() {
  const windows = Array.from(windowLayer.querySelectorAll(".app-window"));
  if (windows.length === 0) {
    activeAppLabel.textContent = translateMora("desktop", "Desktop");
  } else {
    windows.sort((a, b) => Number(b.style.zIndex) - Number(a.style.zIndex));
    const topWindow = windows[0];
    activeAppLabel.textContent = appDefinitions[topWindow.dataset.window].name;
  }
  document.querySelectorAll(".dock-item").forEach((item) => {
    item.classList.toggle("is-running", Boolean(windowLayer.querySelector('[data-window="' + item.getAttribute("data-app") + '"]')));
  });
}

function focusWindow(appWindow) {
  appWindow.style.zIndex = String(++nextZIndex);
  updateActiveApp();
}

function openApp(requestedAppId) {
  let appId = requestedAppId;
  let initialModule = null;

  if (CONCEPT_APP_IDS.has(requestedAppId) || LEGACY_SUITE_MODULE_IDS.has(requestedAppId)) {
    appId = "duck-suite";
    initialModule = requestedAppId;
  } else if (Object.prototype.hasOwnProperty.call(SUITE_APP_ALIASES, requestedAppId)) {
    appId = "duck-suite";
    initialModule = SUITE_APP_ALIASES[requestedAppId];
  }

  const definition = appDefinitions[appId];
  if (!definition) return;
  if (appId !== "rcc-center") {
    recordRccBrowserUsage(appId, "window.open");
    if (appId === "cockos" || appId === "ventusample-workbench") {
      recordRccBrowserUsage(appId, "surface.partial");
    }
  }
  let appWindow = windowLayer.querySelector('[data-window="' + appId + '"]');
  if (appWindow) {
    if (initialModule && typeof appWindow.__openSuiteSection === "function") {
      appWindow.__openSuiteSection(initialModule);
    }
    focusWindow(appWindow);
    return;
  }

  appWindow = document.createElement("section");
  appWindow.className = "app-window" + (appId === "duck-suite" ? " duck-suite-window" : "");
  appWindow.dataset.window = appId;
  appWindow.setAttribute("role", "dialog");
  appWindow.setAttribute("aria-modal", "false");
  appWindow.setAttribute("aria-label", definition.name);
  appWindow.style.setProperty("--accent", definition.color);
  appWindow.style.zIndex = String(++nextZIndex);
  appWindow.innerHTML =
    '<header class="window-titlebar" data-cursor="move"><span class="window-app-icon">' + definition.glyph + '</span><span class="window-title">' + definition.name + '</span><button class="window-close" data-action="close" aria-label="Закрыть окно">×</button></header>' +
    '<div class="window-body">' + panelMarkup(appId) + '</div>';
  windowLayer.appendChild(appWindow);
  const windowBody = appWindow.querySelector(".window-body");

  if (appId === "duck-suite") {
    const disposeSuite = mountConceptSuite(windowBody, {
      initialModule,
      openApp,
      notify: showToast,
      renderLegacyPanel: (moduleId, target) => {
        target.innerHTML = panelMarkup(moduleId);
      }
    });
    if (typeof disposeSuite === "function") {
      appWindow.__disposeConceptPanel = disposeSuite;
      appWindow.__openSuiteSection = (moduleId) => disposeSuite.openSection(moduleId);
    }
  } else {
    windowBody.innerHTML = panelMarkup(appId);
  }

  renderExtensionEntries(appWindow);
  if (appId === "dak-system") initializeDakSystemPanel(appWindow);
  if (appId === "mora-commons") initializeCommonsPanel(appWindow);
  if (appId === "sestem") initializeSystemAtlasPanel(appWindow);
  if (appId === "system-tools") initializeSystemToolsPanel(appWindow);
  if (appId === "rcc-center") initializeRccBrowserCenter(appWindow);
  if (appId === "red-sparrow") initRedSparrowPanel(appWindow);
  if (appId === "media-studio") initMediaStudioPanel(appWindow);

  const left = Math.max(12, Math.round((window.innerWidth - appWindow.offsetWidth) / 2));
  const top = Math.max(12, Math.round((window.innerHeight - appWindow.offsetHeight) / 2) - 12);
  appWindow.style.left = left + "px";
  appWindow.style.top = top + "px";
  appWindow.style.transform = "none";
  focusWindow(appWindow);
  appWindow.querySelector(".window-close").focus();
  showToast(definition.name + " открыто");
}

function closeWindow(appWindow) {
  if (!appWindow) return;
  if (typeof appWindow.__disposeConceptPanel === "function") {
    appWindow.__disposeConceptPanel();
    delete appWindow.__disposeConceptPanel;
  }
  appWindow.remove();
  updateActiveApp();
}

function closeTopWindow() {
  const windows = Array.from(windowLayer.querySelectorAll(".app-window"));
  if (!windows.length) return;
  windows.sort((a, b) => Number(b.style.zIndex) - Number(a.style.zIndex));
  closeWindow(windows[0]);
}

function startWindowDrag(appWindow, header, pointerEvent) {
  if (pointerEvent.target.closest("button")) return;
  const rect = appWindow.getBoundingClientRect();
  const offsetX = pointerEvent.clientX - rect.left;
  const offsetY = pointerEvent.clientY - rect.top;
  header.setPointerCapture(pointerEvent.pointerId);
  focusWindow(appWindow);

  function move(moveEvent) {
    if (moveEvent.pointerId !== pointerEvent.pointerId) return;
    const width = appWindow.offsetWidth;
    const height = appWindow.offsetHeight;
    const maxLeft = Math.max(8, window.innerWidth - width - 8);
    const maxTop = Math.max(56, window.innerHeight - height - 72);
    const left = Math.min(maxLeft, Math.max(8, moveEvent.clientX - offsetX));
    const top = Math.min(maxTop, Math.max(56, moveEvent.clientY - offsetY));
    appWindow.style.left = left + "px";
    appWindow.style.top = top + "px";
  }

  function stop(stopEvent) {
    if (stopEvent.pointerId !== pointerEvent.pointerId) return;
    header.removeEventListener("pointermove", move);
    header.removeEventListener("pointerup", stop);
    header.removeEventListener("pointercancel", stop);
  }

  header.addEventListener("pointermove", move);
  header.addEventListener("pointerup", stop);
  header.addEventListener("pointercancel", stop);
}

document.addEventListener("click", (event) => {
  const rccRefresh = event.target.closest('[data-action="rcc-refresh"]');
  if (rccRefresh) {
    renderRccBrowserCenter(rccRefresh.closest(".app-window"));
    return;
  }
  const rccClear = event.target.closest('[data-action="rcc-clear"]');
  if (rccClear) {
    try {
      localStorage.removeItem(RCC_BROWSER_USAGE_KEY);
      renderRccBrowserCenter(rccClear.closest(".app-window"));
      showToast("Локальная история RCC очищена");
    } catch {
      showToast("Не удалось очистить локальную историю RCC");
    }
    return;
  }

  const saveRedSparrow = event.target.closest('[data-action="save-red-sparrow"]');
  if (saveRedSparrow) {
    const owner = saveRedSparrow.closest(".app-window");
    const input = owner && owner.querySelector("[data-red-sparrow-note]");
    const status = owner && owner.querySelector("[data-red-sparrow-status]");
    const note = input ? input.value.slice(0, 6000) : "";
    writeLocalDocument("red-sparrow.notes", { text: note }).then((result) => {
      if (status) status.textContent = currentLocale === "zh-Hans"
        ? (result.backend === "indexeddb" ? "已保存到本机 IndexedDB。" : "已保存到本机浏览器备用存储。")
        : (result.backend === "indexeddb" ? "Сохранено в локальную IndexedDB." : "Сохранено в локальном резервном хранилище браузера.");
      showToast(currentLocale === "zh-Hans" ? "创作笔记已保存" : "Творческие заметки сохранены");
    }).catch(() => {
      if (status) status.textContent = currentLocale === "zh-Hans" ? "保存失败；请复制文本。" : "Не удалось сохранить; скопируйте текст.";
    });
    return;
  }
  const setupComplete = event.target.closest('[data-action="setup-complete"]');
  if (setupComplete) {
    const status = setupComplete.closest(".app-window").querySelector("[data-setup-status]");
    try {
      localStorage.setItem("DAK.mora.setupup.v1", new Date().toISOString());
      if (status) status.textContent = "Настройка DAK завершена и сохранена в профиле браузера.";
      showToast("Первичная настройка DAK завершена");
    } catch {
      if (status) status.textContent = "Не удалось сохранить состояние настройки.";
    }
    return;
  }

  const extensionRemove = event.target.closest("[data-extension-remove]");
  if (extensionRemove) {
    const appId = extensionRemove.dataset.extensionApp;
    const index = Number(extensionRemove.dataset.extensionRemove);
    const entries = loadExtensionEntries(appId);
    if (!EXTENSION_APP_IDS.has(appId) || !Number.isInteger(index) || index < 0 || index >= entries.length) return;
    entries.splice(index, 1);
    const owner = extensionRemove.closest(".app-window");
    if (!saveExtensionEntries(appId, entries)) {
      const status = owner && owner.querySelector("[data-extension-status]");
      if (status) status.textContent = "Не удалось обновить локальный список.";
      return;
    }
    if (owner) {
      renderExtensionEntries(owner);
      const status = owner.querySelector("[data-extension-status]");
      if (status) status.textContent = "Запись удалена из локального списка.";
    }
    return;
  }

  const beatSave = event.target.closest('[data-action="save-beat-profile"]');
  if (beatSave) {
    const owner = beatSave.closest(".app-window");
    const bpm = Number(owner.querySelector('[data-beat-range="bpm"]').value);
    const swing = Number(owner.querySelector('[data-beat-range="swing"]').value);
    try {
      localStorage.setItem("DAK.mora.concrete-thump.v1", JSON.stringify({ bpm, swing, savedAt: new Date().toISOString() }));
      owner.querySelector("[data-beat-status]").textContent = "Профиль " + bpm + " BPM / " + swing + "% сохранён локально.";
      showToast("Ритмический профиль сохранён");
    } catch {
      owner.querySelector("[data-beat-status]").textContent = "Не удалось сохранить профиль браузера.";
    }
    return;
  }

  const shareReview = event.target.closest('[data-action="review-share"]');
  if (shareReview) {
    const owner = shareReview.closest(".app-window");
    const total = owner.querySelectorAll("[data-share-check]").length;
    const checked = owner.querySelectorAll("[data-share-check]:checked").length;
    owner.querySelector("[data-share-status]").textContent =
      checked + " из " + total + " пунктов отмечено. Проверьте получателя и содержимое передачи самостоятельно.";
    return;
  }

  const systemHome = event.target.closest("[data-system-home]");
  if (systemHome) {
    const owner = systemHome.closest(".app-window");
    if (owner && owner.dataset.window === "dak-system") {
      owner.dataset.activeModule = "dak-system";
      owner.querySelector(".window-body").innerHTML = panelMarkup("dak-system");
      initializeDakSystemPanel(owner);
    }
    return;
  }

  const systemModuleButton = event.target.closest("[data-system-module]");
  if (systemModuleButton) {
    const owner = systemModuleButton.closest(".app-window");
    const module = dakSystemRegistry && dakSystemRegistry.modules.find(
      (item) => item.id === systemModuleButton.dataset.systemModule
    );
    if (owner && owner.dataset.window === "dak-system" && module) {
      renderDakSystemModule(owner, module);
    }
    return;
  }

  const opener = event.target.closest("[data-app]");
  if (opener) {
    const owner = opener.closest(".app-window");
    if (owner && owner.dataset.window === "dak-system") {
      const module = dakSystemRegistry && dakSystemRegistry.modules.find(
        (item) => item.panel_id === opener.dataset.app || item.id === opener.dataset.app
      );
      renderDakSystemModule(owner, module || {
        id: opener.dataset.app,
        name: appDefinitions[opener.dataset.app]?.name || opener.dataset.app,
        description: appDefinitions[opener.dataset.app]?.subtitle || "Внутренний раздел DAK System.",
        panel_id: opener.dataset.app,
        maturity: "internal-panel"
      });
      return;
    }
    openApp(opener.dataset.app);
    return;
  }

  const closeButton = event.target.closest('[data-action="close"]');
  if (closeButton) {
    closeWindow(closeButton.closest(".app-window"));
    return;
  }

  const switchButton = event.target.closest('.switch[role="switch"]');
  if (switchButton) {
    const enabled = switchButton.getAttribute("aria-checked") !== "true";
    switchButton.setAttribute("aria-checked", String(enabled));
    const owner = switchButton.closest(".app-window");
    const activeModule = owner ? (owner.dataset.activeModule || owner.dataset.window) : "";
    if (owner && activeModule === "gloverty") {
      const active = Array.from(owner.querySelectorAll('.switch[aria-checked="true"]')).length;
      const status = owner.querySelector("[data-scene-status]");
      status.textContent = active ? "Активных сценариев: " + active + ". Реальные устройства не затрагиваются." : "Все сценарии выключены.";
    }
    if (owner && activeModule === "unify") {
      const status = owner.querySelector("[data-device-status]");
      status.textContent = "Состояния демонстрационных подключений обновлены. Реальное подключение не выполняется.";
      const state = switchButton.getAttribute("aria-checked") === "true" ? "ПОДКЛЮЧЕНО" : "ОТКЛЮЧЕНО";
      showToast("Состояние изменено: " + state.toLowerCase());
    }
    return;
  }

  const recordButton = event.target.closest('[data-action="record"]');
  if (recordButton) {
    const recording = recordButton.classList.toggle("recording");
    recordButton.querySelector("[data-record-label]").textContent = recording ? "Остановить" : "Начать запись";
    recordButton.closest(".app-window").querySelector("[data-record-status]").textContent = recording ? "Идёт демонстрационная запись · 00:01" : "Запись остановлена · 00:01";
    showToast(recording ? "Демонстрационная запись началась" : "Демонстрационная запись остановлена");
    return;
  }

  const photo = event.target.closest("[data-photo]");
  if (photo) {
    photo.classList.toggle("selected");
    const status = photo.closest(".app-window").querySelector("[data-photo-status]");
    status.textContent = photo.classList.contains("selected") ? "Выбрано: " + photo.dataset.photo : "Выделение снято.";
    return;
  }

  const directionTab = event.target.closest("[data-direction-tab]");
  if (directionTab) {
    const panel = directionTab.closest(".app-window");
    panel.querySelectorAll(".compass-tab").forEach((tab) => tab.classList.toggle("active", tab === directionTab));
    panel.querySelector("[data-direction]").textContent = directionTab.dataset.directionTab;
    panel.querySelector("[data-bearing]").textContent = "Азимут " + directionTab.dataset.bearingValue + "°";
    return;
  }

  const gameMode = event.target.closest('[data-action="game-mode"]');
  if (gameMode) {
    const enabled = gameMode.dataset.enabled !== "true";
    gameMode.dataset.enabled = String(enabled);
    gameMode.textContent = enabled ? "Выключить" : "Включить";
    showToast(enabled ? "Игровой профиль включён (демо)" : "Игровой профиль выключен");
  }

  const gameButton = event.target.closest('[data-action="game-launch"]');
  if (gameButton) {
    showToast("Запуск игр пока представлен демонстрационной карточкой");
  }
});

document.addEventListener("input", (event) => {
  const cursorRange = event.target.closest('[data-cursor-field="sizePx"], [data-cursor-field="animationSpeedPercent"]');
  if (cursorRange) {
    const key = cursorRange.dataset.cursorField;
    const output = cursorRange.closest(".cursor-range-field")?.querySelector("[data-cursor-value]");
    if (output) output.textContent = cursorRange.value + (key === "sizePx" ? " px" : "%");
    return;
  }
  const beatRange = event.target.closest("[data-beat-range]");
  if (beatRange) {
    const output = beatRange.closest(".extension-range-row").querySelector('[data-beat-value="' + beatRange.dataset.beatRange + '"]');
    if (output) output.textContent = beatRange.dataset.beatRange === "bpm" ? beatRange.value + " BPM" : beatRange.value + "%";
    return;
  }
  const range = event.target.closest("[data-range]");
  if (!range) return;
  const valueLabel = range.closest(".control-row").querySelector('[data-range-value="' + range.dataset.range + '"]');
  if (valueLabel) valueLabel.textContent = range.value + "%";
});

windowLayer.addEventListener("pointerdown", (event) => {
  const appWindow = event.target.closest(".app-window");
  if (!appWindow) return;
  focusWindow(appWindow);
  const header = event.target.closest(".window-titlebar");
  if (header && event.button === 0) startWindowDrag(appWindow, header, event);
});

document.addEventListener("keydown", (event) => {
  if (event.key === "Escape") {
    closeTopWindow();
  }
});


document.addEventListener("submit", (event) => {
  const extensionForm = event.target.closest("[data-extension-form]");
  if (extensionForm) {
    event.preventDefault();
    const appId = extensionForm.dataset.extensionApp;
    const input = extensionForm.querySelector("[data-extension-input]");
    const value = input ? input.value.trim() : "";
    const status = extensionForm.closest(".app-window").querySelector("[data-extension-status]");
    if (!EXTENSION_APP_IDS.has(appId)) return;
    if (!value) {
      if (status) status.textContent = "Введите текст перед добавлением.";
      return;
    }
    const entries = loadExtensionEntries(appId);
    if (entries.length >= 100) {
      if (status) status.textContent = "Достигнут предел в 100 записей для этого списка.";
      return;
    }
    entries.push(value.slice(0, 160));
    if (!saveExtensionEntries(appId, entries)) {
      if (status) status.textContent = "Хранилище браузера недоступно или заполнено.";
      return;
    }
    input.value = "";
    renderExtensionEntries(extensionForm.closest(".app-window"));
    if (status) status.textContent = "Сохранено локально · " + entries.length + " записей.";
    return;
  }

  const form = event.target.closest("[data-intent-form]");
  if (!form) return;
  event.preventDefault();

  const appWindow = form.closest(".app-window");
  const input = form.querySelector("[data-intent-input]");
  pendingIntentPlan = buildIntentPlan(input.value);
  renderIntentPlan(appWindow, pendingIntentPlan);
});

document.addEventListener("click", (event) => {
  const approve = event.target.closest('[data-action="approve-intent"]');
  if (approve) {
    executeApprovedPlan();
    return;
  }

  const deny = event.target.closest('[data-action="deny-intent"]');
  if (deny) {
    pendingIntentPlan = null;
    renderIntentPlan(deny.closest(".app-window"), null);
    showToast("План отклонён");
    return;
  }

  const capability = event.target.closest("[data-capability]");
  if (capability) {
    const name = capability.dataset.capability;
    if (!(name in preferences.permissions)) return;
    preferences.permissions[name] = capability.getAttribute("aria-pressed") !== "true";
    persistPreferences();
    updateSecurityPanel();
    showToast("Предпочтение доступа сохранено");
    return;
  }

  const profile = event.target.closest("[data-power-profile]");
  if (profile) {
    const value = profile.dataset.powerProfile;
    if (!["saver", "balanced", "performance"].includes(value)) return;
    preferences.powerProfile = value;
    persistPreferences();
    updateWorkspacePanel();
    showToast("Профиль оболочки: " + value);
    return;
  }

  const cursorToggle = event.target.closest("[data-cursor-toggle]");
  if (cursorToggle) {
    const key = cursorToggle.dataset.cursorToggle;
    if (!Object.hasOwn(preferences.cursor, key) || typeof preferences.cursor[key] !== "boolean") return;
    preferences.cursor[key] = !preferences.cursor[key];
    persistPreferences();
    updateWorkspacePanel();
    showToast("Профиль курсора сохранён");
    return;
  }
  const resetCursor = event.target.closest('[data-action="reset-cursor-profile"]');
  if (resetCursor) {
    preferences.cursor = normalizePreferences({}).cursor;
    persistPreferences();
    updateWorkspacePanel();
    showToast("Профиль курсора сброшен");
    return;
  }

  const setting = event.target.closest("[data-setting]");
  if (setting) {
    if (setting.dataset.setting === "focusMode") {
      preferences.focusMode = !preferences.focusMode;
    } else if (setting.dataset.setting === "reducedMotion") {
      preferences.appearance.reducedMotion = !preferences.appearance.reducedMotion;
    } else {
      return;
    }
    persistPreferences();
    updateWorkspacePanel();
    showToast("Настройки рабочего пространства сохранены");
    return;
  }

  const saveRecovery = event.target.closest('[data-action="save-recovery"]');
  if (saveRecovery) {
    const snapshot = createRecoverySnapshot(preferences);
    try {
      localStorage.setItem(RECOVERY_KEY, JSON.stringify(snapshot));
      setRecoveryStatus("Профиль DAK сохранён: " + new Date(snapshot.createdAt).toLocaleString("ru-RU"));
      showToast("Точка настроек DAK сохранена");
    } catch {
      setRecoveryStatus("Не удалось сохранить профиль: локальное хранилище недоступно.");
    }
    return;
  }

  const restoreRecovery = event.target.closest('[data-action="restore-recovery"]');
  if (restoreRecovery) {
    try {
      const raw = localStorage.getItem(RECOVERY_KEY);
      const snapshot = raw ? validateRecoverySnapshot(JSON.parse(raw)) : null;
      if (!snapshot) {
        setRecoveryStatus("Нет действительной точки восстановления настроек DAK.");
        return;
      }
      preferences = normalizePreferences(snapshot.preferences);
      persistPreferences();
      updateSecurityPanel();
      updateWorkspacePanel();
      setRecoveryStatus("Настройки DAK восстановлены из точки от " + new Date(snapshot.createdAt).toLocaleString("ru-RU"));
      showToast("Профиль DAK восстановлен");
    } catch {
      setRecoveryStatus("Восстановление невозможно: хранилище недоступно или данные повреждены.");
    }
    return;
  }

  const updatePreview = event.target.closest('[data-action="preview-update"]');
  if (updatePreview) {
    const output = updatePreview.closest(".app-window").querySelector("[data-update-preview]");
    output.textContent = "План: проверить подпись пакета → проверить свободное место → подготовить новый слот → выполнить smoke-test → оставить текущий слот для отката. Это архитектурный preview; updater и образы не подключены.";
  }
});

document.addEventListener("change", async (event) => {
  const rccConsent = event.target.closest("[data-rcc-browser-consent]");
  if (rccConsent) {
    try {
      localStorage.setItem(RCC_BROWSER_ENABLED_KEY, rccConsent.checked ? "true" : "false");
      renderRccBrowserCenter(rccConsent.closest(".app-window"));
      showToast(rccConsent.checked ? "Локальный сбор RCC включён" : "Локальный сбор RCC выключен");
    } catch {
      rccConsent.checked = false;
      showToast("Не удалось изменить настройку локального сбора RCC");
    }
    return;
  }

  const localeSelect = event.target.closest("[data-locale-select]");
  if (localeSelect) { setLocale(localeSelect.value); updateWorkspacePanel(); return; }
  const cursorField = event.target.closest("[data-cursor-field]");
  if (cursorField) {
    const key = cursorField.dataset.cursorField;
    if (!Object.hasOwn(preferences.cursor, key)) return;
    let value = cursorField.value;
    if (key === "sizePx" || key === "animationSpeedPercent") value = Number(value);
    if (key === "themeId" && !CURSOR_THEMES.some(([id]) => id === value)) return;
    if (key === "scaleMode" && !["system", "fixed"].includes(value)) return;
    if (typeof preferences.cursor[key] === "boolean" || !Number.isFinite(key === "sizePx" || key === "animationSpeedPercent" ? value : 1)) return;
    preferences.cursor[key] = value;
    persistPreferences();
    updateWorkspacePanel();
    showToast("Профиль курсора сохранён");
    return;
  }
  const archiveInput = event.target.closest("[data-archive-file]");
  if (archiveInput) {
    const report = archiveInput.closest(".app-window").querySelector("[data-archive-report]");
    const file = archiveInput.files && archiveInput.files[0];
    if (!file) return;
    const supported = /\.(zip|7z|rar|tar|gz|bz2|xz)$/i.test(file.name);
    if (!supported) {
      report.textContent = "Неподдерживаемое расширение архива.";
      return;
    }
    if (file.size > 100 * 1024 * 1024) {
      report.textContent = "Файл превышает локальный предел проверки 100 МБ.";
      return;
    }
    report.textContent = "Файл: " + file.name + "\nРазмер: " + file.size.toLocaleString("ru-RU") +
      " байт\nМетаданные прочитаны. Извлечение содержимого не выполнялось.";
    return;
  }

  const executableInput = event.target.closest("[data-executable-file]");
  if (executableInput) {
    const report = executableInput.closest(".app-window").querySelector("[data-runtime-report]");
    const file = executableInput.files && executableInput.files[0];
    if (!file) return;
    report.textContent = "Читаю заголовок файла локально…";
    try {
      const result = await inspectExecutable(file);
      let details = file.name + "\n" + file.size.toLocaleString("ru-RU") + " байт\n" +
        result.format + " · " + result.architecture + "\n" + result.detail;
      if (executableInput.closest('[data-window="exedotexe"]')) {
        details += "\nSHA-256\n" + await hashFile(file);
      }
      report.textContent = details;
    } catch (error) {
      report.textContent = error.message || "Не удалось прочитать файл.";
    }
    return;
  }

  const provenanceInput = event.target.closest("[data-provenance-file]");
  if (provenanceInput) {
    const report = provenanceInput.closest(".app-window").querySelector("[data-provenance-report]");
    const file = provenanceInput.files && provenanceInput.files[0];
    if (!file) return;
    report.textContent = "Вычисляю SHA-256 в локальном контексте…";
    try {
      const digest = await hashFile(file);
      report.textContent = file.name + "\n" + file.size.toLocaleString("ru-RU") + " байт\nSHA-256\n" + digest;
    } catch (error) {
      report.textContent = error.message || "Не удалось вычислить контрольную сумму.";
    }
  }
});

document.addEventListener("keydown", (event) => {
  if ((event.ctrlKey || event.metaKey) && event.key.toLowerCase() === "k") {
    event.preventDefault();
    openApp("mora-ai");
  }
});

document.documentElement.lang = currentLocale;
applyChromeLocale();
applyPreferences();
updateClock();
window.setInterval(updateClock, 1000);
updateActiveApp();

if ("serviceWorker" in navigator &&
    (location.protocol === "https:" || location.hostname === "localhost" || location.hostname === "127.0.0.1")) {
  window.addEventListener("load", () => {
    navigator.serviceWorker.register("./service-worker.js").catch(() => {
      // The desktop remains usable when offline installation is unavailable.
    });
  });
}