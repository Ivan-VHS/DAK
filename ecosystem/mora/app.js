import { initializeContinuityPanel, continuityPanelMarkup } from "./continuity-panel.js";
import { initializeSettingsCenter } from "./settings-center.js";
import { initializeMoraCategories } from "./category-shell.js";
import { MORA_COMMONS_APPS, MORA_COMMONS_CATEGORIES, filterCommonsApps } from "./commons-catalog.js";
import { createAetherWin03Markup, initializeAetherWin03Panel } from "./aether-win03.js";
import { COMPONENTS as JORA_COMPONENTS, composeJoraRequest } from "./jora.js";
import { MORA_V3_APP_DEFINITIONS, moraV3PanelMarkup, initializeMoraV3Panel, disposeMoraV3Panel } from "./mora-v3-system-apps.js";
import { duckSystemPanelMarkup, initializeDuckSystemPanel, disposeDuckSystemPanel } from "./duck-system-apps.js";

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
import {
  applyResolvedShellConfig,
  createDefaultShellControlConfig,
  detectShellEnvironment,
  exportShellControlConfig,
  loadShellControlConfig,
  normalizeShellControlConfig,
  resolveShellControlConfig,
  saveShellControlConfig,
  SHELL_CONTROL_FIELDS,
  updateShellControlConfig
} from "./shell-control.js";

const DUCK_ACCENT = "#FFD700";

const appDefinitions = {
  cockos: { name: "Cockos", subtitle: "Звук и запись", color: DAK_ACCENT, glyph: "∿" },
  kavun: { name: "Kavun", subtitle: "Фотографии", color: DAK_ACCENT, glyph: "◒" },
  kabon: { name: "Ka-bon", subtitle: "Финансы", color: DAK_ACCENT, glyph: "₴", embedded: true },
  gloverty: { name: "Gloverty", subtitle: "Сценарии", color: DAK_ACCENT, glyph: "ϟ" },
  po: { name: "Po", subtitle: "Компас", color: DAK_ACCENT, glyph: "⌖" },
  illidia: { name: "Illidia", subtitle: "Игры", color: DAK_ACCENT, glyph: "⌘" },
  potreby: { name: "Potreby", subtitle: "Игровой файтинг", color: DAK_ACCENT, glyph: "⚔", embedded: true },
  unify: { name: "Unify", subtitle: "Устройства", color: DAK_ACCENT, glyph: "∞" },
  sestem: { name: "Sestem", subtitle: "Статус системы", color: DAK_ACCENT, glyph: "♟" },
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
  jora: { name: "Jora", subtitle: "Синтез приложений", color: DAK_ACCENT, glyph: "J" },
  "beelzebub-av": { name: "Beelzebub AV", subtitle: "Проверка и защита файлов", color: DAK_ACCENT, glyph: "◇" },
  klipot: { name: "Klipot", subtitle: "Единый центр защиты", color: DAK_ACCENT, glyph: "⬡" },
  "mora-ai": { name: "DAK AI", subtitle: "Намерения и планы", color: DAK_ACCENT, glyph: "✦" },
  security: { name: "Sentinel", subtitle: "Права и доверие", color: DAK_ACCENT, glyph: "◇" },
  updates: { name: "Restore", subtitle: "Обновления и откат", color: DAK_ACCENT, glyph: "↶" },
  runtime: { name: "Bridge", subtitle: "Windows compatibility", color: DAK_ACCENT, glyph: "⇄" },
  workspace: { name: "Control", subtitle: "Быстрые параметры среды", color: DAK_ACCENT, glyph: "⌘" },
  settings: { name: "Настройки", subtitle: "13 системных доменов", color: DAK_ACCENT, glyph: "⚙" },
  provenance: { name: "Proof", subtitle: "Файлы и SHA-256", color: DAK_ACCENT, glyph: "⌁" },
  continuity: { name: "Continuity", subtitle: "LCO · Архив · Evidence", color: DAK_ACCENT, glyph: "◉" },
  "mora-boost": { name: "Duck Boost", subtitle: "Игровая производительность", color: DAK_ACCENT, glyph: "⚡" },
  desktop: { name: "Duck Desktop", subtitle: "Оптимизация рабочего пространства", color: DAK_ACCENT, glyph: "▦" },
  "red-sparrow": { name: "赤雀 · Red Sparrow", subtitle: "Wuxia · постановочная лаборатория", color: DAK_ACCENT, glyph: "雀" },
  "mora-commons": { name: "Duck Commons", subtitle: "Единый центр приложений", color: DAK_ACCENT, glyph: "✣" },
  "reaper-workbench": { name: "Reaper", subtitle: "Язык и toolchain", color: DAK_ACCENT, glyph: "R" },
  "pytyliki-workbench": { name: "Pytyliki", subtitle: "Вычисления и диагностика", color: DAK_ACCENT, glyph: "P" },
  "oplague-workbench": { name: "OPlague", subtitle: "Инспекция устройств", color: DAK_ACCENT, glyph: "O" },
  "ventusample-workbench": { name: "VentuSample", subtitle: "Аудио и DSP", color: DAK_ACCENT, glyph: "V" },
  "kaskad-k3-workbench": { name: "Kaskad K3", subtitle: "Точная radix-1000 арифметика", color: DAK_ACCENT, glyph: "K" },
  "html-library": { name: "HTML Library", subtitle: "Встроенные страницы и инструменты", color: DAK_ACCENT, glyph: "▣", embedded: true },
  newsroom: { name: "Вечерний курьер", subtitle: "Новости внутри Mora", color: DAK_ACCENT, glyph: "▤", embedded: true },
  "hardware-suite": { name: "Hardware Suite", subtitle: "Аппаратные измерения и диагностика", color: DAK_ACCENT, glyph: "⌁", embedded: true },
  "mobile-companion": { name: "DAK Mobile", subtitle: "Мобильная оболочка", color: DAK_ACCENT, glyph: "▧", embedded: true }
};
const APP_ICON_SPRITE = new URL("./artwork/app-icons.svg", import.meta.url).href;
function appIconSvgMarkup(iconId) {
  const safeId = /^[a-z0-9-]+$/.test(iconId || "") ? iconId : "duck-default";
  return `<svg viewBox="0 0 48 48" aria-hidden="true" focusable="false"><use href="${APP_ICON_SPRITE}#app-${safeId}"></use></svg>`;
}
function appIconMarkup(iconId, className) {
  return `<span class="${className}" aria-hidden="true">${appIconSvgMarkup(iconId)}</span>`;
}


const EMBEDDED_PAGE_DEFINITIONS = Object.freeze({
  "potreby-game": {
    title: "Potreby — игровой файтинг",
    label: "Potreby · playable fighting game",
    path: "../../apps/potreby/preview/playable-arena.html",
    description: "Локальный файтинг: 15 бойцов, 40 техник, CPU и локальный режим на двух игроков."
  },
  workspace: {
    title: "Mora — рабочее пространство",
    label: "Главное рабочее пространство",
    path: "../../index.html",
    description: "Единая домашняя страница Mora и подключённые рабочие проекты."
  },
  "desktop-preview": {
    title: "DAK · Mora Desktop",
    label: "DAK Desktop preview",
    path: "../../desktop/index.html",
    description: "Предпросмотр оболочки DAK Desktop. Демонстрационные показатели не являются телеметрией компьютера."
  },
  "newsroom-page": {
    title: "Вечерний курьер · Duck",
    label: "Вечерний курьер",
    path: "../../desktop/newsroom/index.html",
    description: "Встроенная новостная лента Duck на основе настроенных RSS/Atom-источников."
  },
  "desktop-demo": {
    title: "DAK Desktop — preview",
    label: "DAK Desktop concept",
    path: "../desktop-demo/index.html",
    description: "Отдельная концепция рабочего стола DAK."
  },
  "mora-home": {
    title: "Mora OS — рабочий стол и приложения",
    label: "Mora Home concept",
    path: "../desktop-demo/mora-home.html",
    description: "Крупноформатный концепт домашнего экрана Mora."
  },
  "ecosystem-portal": {
    title: "Ivan-VHS — Systems Ecosystem",
    label: "Systems Ecosystem",
    path: "../portal/site/index.html",
    description: "Обзор архитектуры и семейства проектов Ivan-VHS."
  },
  "project-portal": {
    title: "Ivan-VHS Portal — Unified Flow",
    label: "Unified Flow portal",
    path: "../../portal/index.html",
    description: "Портал владения проектами, интеграционных контрактов и релизов."
  },
  "mobile-companion": {
    title: "DAK ANTHEM",
    label: "DAK Mobile",
    path: "../../mobile-dak/index.html",
    description: "Сенсорная мобильная оболочка-компаньон DAK."
  },
  anthem: {
    title: "IVAN-VHS / DAK ANTHEM",
    label: "DAK Anthem",
    path: "../../mobile-dak/blackline.html",
    description: "Отдельный экран DAK Anthem с локальным хост-адаптером."
  },
  "hardware-suite": {
    title: "DAK Hardware Performance Suite",
    label: "Hardware Performance Suite",
    path: "../../mora/hardware/index.html",
    description: "Панель аппаратной производительности; доступность реальных датчиков зависит от native host."
  },
  "budget-planner": {
    title: "500 UAH — бюджетный симулятор",
    label: "Ka-bon · бюджет 500 грн",
    path: "../../projects/pytyliki/docs/resource-allocation-500-uah.html",
    description: "Интерактивный калькулятор распределения тестового бюджета. Это локальная модель, а не подключение к банку."
  },
  "control-center": {
    title: "DAK · System Control Center",
    label: "System Control Center",
    path: "../../control-center/index.html",
    description: "Каталог системных компонентов и инженерных слоёв DAK."
  }
});

function embeddedPageMarkup(pageId, includePicker = false) {
  const page = EMBEDDED_PAGE_DEFINITIONS[pageId] || EMBEDDED_PAGE_DEFINITIONS["desktop-preview"];
  const options = Object.entries(EMBEDDED_PAGE_DEFINITIONS).map(([id, entry]) =>
    '<option value="' + id + '"' + (id === pageId ? " selected" : "") + '>' + entry.label + '</option>'
  ).join("");
  return '<section class="embedded-page-panel">' +
    (includePicker
      ? '<div class="embedded-page-toolbar"><label class="embedded-page-picker">Встроенный экран<select data-embedded-page-select>' + options + '</select></label><span class="embedded-page-hint">Локальные страницы DAK · без отдельного окна браузера</span></div>'
      : '<div class="embedded-page-toolbar"><span class="embedded-page-current">' + page.label + '</span><span class="embedded-page-hint">Встроенное приложение Mora</span></div>') +
    '<iframe class="embedded-page-frame" data-embedded-page-frame src="' + page.path + '" title="' + page.title + '" loading="lazy" referrerpolicy="no-referrer" sandbox="allow-scripts allow-forms allow-same-origin allow-popups"></iframe>' +
    '<p class="embedded-page-status" data-embedded-page-status>' + page.description + '</p>' +
    '</section>';
}

function initializeEmbeddedPagePanel(appWindow) {
  const frame = appWindow.querySelector("[data-embedded-page-frame]");
  const selector = appWindow.querySelector("[data-embedded-page-select]");
  const status = appWindow.querySelector("[data-embedded-page-status]");
  if (!frame) return;

  const loadPage = (pageId) => {
    const page = EMBEDDED_PAGE_DEFINITIONS[pageId];
    if (!page) return;
    frame.title = page.title;
    if (frame.getAttribute("src") !== page.path) frame.setAttribute("src", page.path);
    if (status) status.textContent = page.description;
  };

  if (selector) {
    selector.addEventListener("change", () => loadPage(selector.value));
    loadPage(selector.value);
  } else {
    const pageId = Object.keys(EMBEDDED_PAGE_DEFINITIONS).find((id) =>
      EMBEDDED_PAGE_DEFINITIONS[id].path === frame.getAttribute("src")
    );
    if (pageId) loadPage(pageId);
  }

  frame.addEventListener("load", () => {
    if (status) status.textContent += " · Экран загружен внутри Mora.";
  }, { once: true });
}

const EMBEDDED_PAGE_DEFINITIONS = Object.freeze({
  workspace: {
    title: "Mora — рабочее пространство",
    label: "Главное рабочее пространство",
    path: "../../index.html",
    description: "Единая домашняя страница Mora и подключённые рабочие проекты."
  },
  "desktop-preview": {
    title: "DAK · Mora Desktop",
    label: "DAK Desktop preview",
    path: "../../desktop/index.html",
    description: "Предпросмотр оболочки DAK Desktop. Демонстрационные показатели не являются телеметрией компьютера."
  },
  "newsroom-page": {
    title: "Вечерний курьер · Duck",
    label: "Вечерний курьер",
    path: "../../desktop/newsroom/index.html",
    description: "Встроенная новостная лента Duck на основе настроенных RSS/Atom-источников."
  },
  "desktop-demo": {
    title: "DAK Desktop — preview",
    label: "DAK Desktop concept",
    path: "../desktop-demo/index.html",
    description: "Отдельная концепция рабочего стола DAK."
  },
  "mora-home": {
    title: "Mora OS — рабочий стол и приложения",
    label: "Mora Home concept",
    path: "../desktop-demo/mora-home.html",
    description: "Крупноформатный концепт домашнего экрана Mora."
  },
  "ecosystem-portal": {
    title: "Ivan-VHS — Systems Ecosystem",
    label: "Systems Ecosystem",
    path: "../portal/site/index.html",
    description: "Обзор архитектуры и семейства проектов Ivan-VHS."
  },
  "project-portal": {
    title: "Ivan-VHS Portal — Unified Flow",
    label: "Unified Flow portal",
    path: "../../portal/index.html",
    description: "Портал владения проектами, интеграционных контрактов и релизов."
  },
  "mobile-companion": {
    title: "DAK ANTHEM",
    label: "DAK Mobile",
    path: "../../mobile-dak/index.html",
    description: "Сенсорная мобильная оболочка-компаньон DAK."
  },
  anthem: {
    title: "IVAN-VHS / DAK ANTHEM",
    label: "DAK Anthem",
    path: "../../mobile-dak/blackline.html",
    description: "Отдельный экран DAK Anthem с локальным хост-адаптером."
  },
  "hardware-suite": {
    title: "DAK Hardware Performance Suite",
    label: "Hardware Performance Suite",
    path: "../../mora/hardware/index.html",
    description: "Панель аппаратной производительности; доступность реальных датчиков зависит от native host."
  },
  "budget-planner": {
    title: "500 UAH — бюджетный симулятор",
    label: "Ka-bon · бюджет 500 грн",
    path: "../../projects/pytyliki/docs/resource-allocation-500-uah.html",
    description: "Интерактивный калькулятор распределения тестового бюджета. Это локальная модель, а не подключение к банку."
  },
  "control-center": {
    title: "DAK · System Control Center",
    label: "System Control Center",
    path: "../../control-center/index.html",
    description: "Каталог системных компонентов и инженерных слоёв DAK."
  }
});

function embeddedPageMarkup(pageId, includePicker = false) {
  const page = EMBEDDED_PAGE_DEFINITIONS[pageId] || EMBEDDED_PAGE_DEFINITIONS["desktop-preview"];
  const options = Object.entries(EMBEDDED_PAGE_DEFINITIONS).map(([id, entry]) =>
    '<option value="' + id + '"' + (id === pageId ? " selected" : "") + '>' + entry.label + '</option>'
  ).join("");
  return '<section class="embedded-page-panel">' +
    (includePicker
      ? '<div class="embedded-page-toolbar"><label class="embedded-page-picker">Встроенный экран<select data-embedded-page-select>' + options + '</select></label><span class="embedded-page-hint">Локальные страницы DAK · без отдельного окна браузера</span></div>'
      : '<div class="embedded-page-toolbar"><span class="embedded-page-current">' + page.label + '</span><span class="embedded-page-hint">Встроенное приложение Mora</span></div>') +
    '<iframe class="embedded-page-frame" data-embedded-page-frame src="' + page.path + '" title="' + page.title + '" loading="lazy" referrerpolicy="no-referrer" sandbox="allow-scripts allow-forms allow-same-origin allow-popups"></iframe>' +
    '<p class="embedded-page-status" data-embedded-page-status>' + page.description + '</p>' +
    '</section>';
}

function initializeEmbeddedPagePanel(appWindow) {
  const frame = appWindow.querySelector("[data-embedded-page-frame]");
  const selector = appWindow.querySelector("[data-embedded-page-select]");
  const status = appWindow.querySelector("[data-embedded-page-status]");
  if (!frame) return;

  const loadPage = (pageId) => {
    const page = EMBEDDED_PAGE_DEFINITIONS[pageId];
    if (!page) return;
    frame.title = page.title;
    if (frame.getAttribute("src") !== page.path) frame.setAttribute("src", page.path);
    if (status) status.textContent = page.description;
  };

  if (selector) {
    selector.addEventListener("change", () => loadPage(selector.value));
    loadPage(selector.value);
  } else {
    const pageId = Object.keys(EMBEDDED_PAGE_DEFINITIONS).find((id) =>
      EMBEDDED_PAGE_DEFINITIONS[id].path === frame.getAttribute("src")
    );
    if (pageId) loadPage(pageId);
  }

  frame.addEventListener("load", () => {
    if (status) status.textContent += " · Экран загружен внутри Mora.";
  }, { once: true });
}

const concreteThumpSessions = new WeakMap();

const windowLayer = document.getElementById("window-layer");
const activeAppLabel = document.getElementById("active-app");
const toastElement = document.getElementById("toast");

const bladeLauncher = document.getElementById("blade-launcher");
const bladeStrip = document.getElementById("blade-strip");
const bladeCounter = document.getElementById("blade-counter");
const bladeStatus = document.getElementById("blade-status");
const bladeDetails = document.getElementById("blade-details");
const BLADE_FAVORITES_KEY = "duckos.mora.launcher-favorites.v1";

const BLADE_CHANNELS = Object.freeze({
  all: { label: "Все", appIds: null },
  favorites: { label: "Избранное", appIds: null },
  creation: {
    label: "Создание",
    appIds: ["cockos", "kavun", "moi", "gloverty", "olaab", "concrete-thump", "orriganize", "poi", "poi-2", "love-il"]
  },
  games: { label: "Игры", appIds: ["illidia", "gamecharager", "mora-boost"] },
  media: { label: "Медиа", appIds: ["kavun", "olaab", "cockos", "newsroom"] },
  tools: { label: "Инструменты", appIds: ["kabon", "po", "unify", "abriganza", "seu-beu", "po-2", "exedotexe", "hardware-suite"] },
  system: {
    label: "Система",
    appIds: ["sestem", "setupup", "mora-ai", "security", "klipot", "beelzebub-av", "updates", "runtime", "workspace", "provenance", "desktop", "mora-commons", "html-library", "mobile-companion"]
  }
});

function loadBladeFavorites() {
  try {
    const saved = JSON.parse(localStorage.getItem(BLADE_FAVORITES_KEY) || "[]");
    if (!Array.isArray(saved)) return new Set();
    return new Set(saved.filter((id) => Object.prototype.hasOwnProperty.call(appDefinitions, id)));
  } catch {
    return new Set();
  }
}

const bladeState = {
  channel: "all",
  index: 0,
  apps: [],
  favorites: loadBladeFavorites()
};

let nextZIndex = 10;
let toastTimeout = null;


let preferences = loadPreferences();
let pendingIntentPlan = null;

const LOCALE_KEY = "dakos.mora.locale.v1";
const LOCALE_TEXT = {
  "ru-RU": { desktop:"Рабочий стол", system:"Система", systemStatus:"Состояние системы", dateContext:"РАБОЧЕЕ ПРОСТРАНСТВО", welcome:"Спокойный вечер начинается с порядка.", yourSpace:"ВАШЕ ПРОСТРАНСТВО", applications:"Приложения", appsCount:"36 ПРИЛОЖЕНИЙ И ИНСТРУМЕНТОВ", dock:"Панель приложений", audio:"Звук и запись", photos:"Фотографии", finance:"Финансы", routines:"Сценарии", compass:"Компас", games:"Игры", devices:"Устройства", expensesToday:"РАСХОДЫ СЕГОДНЯ", devicesLabel:"УСТРОЙСТВА", connected:"подключено", offline:"ОФЛАЙН" },
  "zh-CN": { desktop:"桌面", system:"系统", systemStatus:"系统状态", dateContext:"工作空间", welcome:"让宁静的夜晚从井然有序开始。", yourSpace:"您的空间", applications:"应用程序", appsCount:"36 个应用与工具", dock:"应用程序坞", audio:"音频与录音", photos:"照片", finance:"财务", routines:"场景", compass:"指南针", games:"游戏", devices:"设备", expensesToday:"今日支出", devicesLabel:"设备", connected:"已连接", offline:"离线" }
};
function readLocale() {
  try { const value = localStorage.getItem(LOCALE_KEY); return value === "zh-CN" || value === "ru-RU" ? value : "ru-RU"; }
  catch { return "ru-RU"; }
}
let currentLocale = readLocale();
let shellControlConfig = loadShellControlConfig();
let shellControlEnvironment = detectShellEnvironment(window);
let resolvedShellControl = resolveShellControlConfig(shellControlConfig, shellControlEnvironment);
function applyChromeLocale() {
  document.documentElement.lang = currentLocale;
  document.documentElement.dir = getMoraDirection();
  document.querySelectorAll("[data-i18n]").forEach((element) => {
    element.textContent = getMoraMessage(element.dataset.i18n);
  });
  document.querySelectorAll("[data-i18n-aria]").forEach((element) => {
    element.setAttribute("aria-label", getMoraMessage(element.dataset.i18nAria));
  });
  document.querySelectorAll("[data-i18n-placeholder]").forEach((element) => {
    const value = dictionary[element.dataset.i18nPlaceholder];
    if (typeof value === "string") element.setAttribute("placeholder", value);
  });
  if (windowLayer.querySelectorAll(".app-window").length === 0) activeAppLabel.textContent = dictionary.desktop;
}

async function setLocale(locale) {
  if (!setMoraLocale(locale)) {
    showToast(getMoraMessage("localeSaveError"));
    return false;
  }
  applyChromeLocale();
  updateClock();
  const control = windowLayer.querySelector('[data-window="workspace"]');
  if (control) control.querySelector(".window-body").innerHTML = panelMarkup("workspace");
  updateWorkspacePanel();
  const sparrow = windowLayer.querySelector('[data-window="red-sparrow"]');
  if (sparrow) {
    const note = sparrow.querySelector("[data-red-sparrow-note]")?.value || "";
    sparrow.querySelector(".window-body").innerHTML = redSparrowPanelMarkup();
    const input = sparrow.querySelector("[data-red-sparrow-note]");
    if (input) input.value = note;
    initRedSparrowPanel(sparrow);
  }
  showToast(getMoraMessage("localeChanged"));
  return true;
}

let moraThemeDocument = null;

function applyThemeDocument(themeDocument) {
  if (!themeDocument || themeDocument.schema !== "mora.theme.v1" ||
      !themeDocument.palettes || !themeDocument.shape || !themeDocument.motion) return false;
  const mode = preferences.appearance.theme === "light" ? "light" : "dark";
  const palette = themeDocument.palettes[mode];
  if (!palette) return false;
  const root = document.documentElement;
  root.dataset.theme = mode;
  root.style.colorScheme = mode;
  const set = (key, value) => {
    if (typeof value === "string" && value.length > 0) root.style.setProperty(key, value);
  };
  const bounded = (value, min, max, fallback) =>
    Number.isFinite(value) ? Math.min(max, Math.max(min, value)) : fallback;
  const materialColor = (material, fallback) => {
    const color = typeof material?.fill === "string" ? material.fill : fallback;
    const alpha = bounded(material?.opacity, 0, 1, 0.9);
    const match = /^#([0-9a-f]{6})$/i.exec(color);
    if (!match) return color;
    const value = Number.parseInt(match[1], 16);
    return "rgba(" + ((value >> 16) & 255) + "," + ((value >> 8) & 255) + "," + (value & 255) + "," + alpha + ")";
  };
  // Shell theme/profile owns semantic colors through the MORA token cascade.
  // The legacy theme document may still tune material response, shape and motion,
  // but must not write inline palette values that would defeat MORA Light/Dark
  // or the user's selected Classic/Tactical/Explorer/Sovereign profile.
  void palette;
  set("--mora-glass-background", materialColor(materials.backgroundGlass, "rgba(7,7,7,.88)"));
  set("--mora-glass-content", materialColor(materials.contentGlass, "rgba(17,17,17,.88)"));
  set("--mora-glass-modal", materialColor(materials.modalGlass, "rgba(17,17,17,.94)"));
  set("--mora-background-blur", bounded(materials.backgroundGlass.blurPx, 0, 36, 28) + "px");
  set("--mora-content-blur", bounded(materials.contentGlass.blurPx, 0, 36, 18) + "px");
  set("--mora-modal-blur", bounded(materials.modalGlass.blurPx, 0, 36, 32) + "px");
  set("--mora-grain-opacity", String(bounded(materials.modalGlass.grainOpacity, 0, 0.05, 0.03)));
  set("--mora-specular-opacity", String(bounded(materials.modalGlass.specularOpacity, 0, 0.25, 0.12)));
  set("--mora-radius-window", bounded(shape.windowRadius, 4, 8, 6) + "px");
  set("--mora-radius-card", bounded(shape.cardRadius, 4, 8, 6) + "px");
  set("--mora-radius-control", bounded(shape.controlRadius, 4, 8, 4) + "px");
  set("--motion-fast", bounded(motion.fastMs, 0, 300, 120) + "ms");
  set("--motion-standard", bounded(motion.standardMs, 0, 300, 180) + "ms");
  set("--motion-spatial", bounded(motion.spatialMs, 0, 300, 220) + "ms");
  set("--motion-emphasis", bounded(motion.emphasisMs, 0, 300, 280) + "ms");
  set("--ease-spring", motion.easing.spring);
  set("--ease-snappy", motion.easing.snappy);
  set("--ease-strict", motion.easing.strict);
}

async function loadThemeDocument() {
  try {
    const response = await fetch("./theme.json", { cache: "no-cache", credentials: "same-origin" });
    if (!response.ok) return;
    const themeDocument = await response.json();
    if (applyThemeDocument(themeDocument)) moraThemeDocument = themeDocument;
  } catch {
    /* Built-in CSS tokens remain available offline and in static previews. */
  }
}
function prefersReducedMotion() {
  return preferences.appearance.reducedMotion ||
    (typeof window.matchMedia === "function" &&
     window.matchMedia("(prefers-reduced-motion: reduce)").matches);
}
function applyPreferences() {
  const root = document.documentElement;
  root.dataset.theme = preferences.appearance.theme === "light" ? "light" : "dark";
  root.classList.toggle("reduce-motion", preferences.appearance.reducedMotion);
  root.classList.toggle("reduce-transparency", preferences.appearance.reducedTransparency);
  root.dataset.density = preferences.appearance.density;
  document.body.classList.toggle("focus-mode", preferences.focusMode);
  root.dataset.powerProfile = preferences.powerProfile;
  if (moraThemeDocument) applyThemeDocument(moraThemeDocument);
}

function persistPreferences() {
  preferences = normalizePreferences(preferences);
  savePreferences(preferences);
  applyPreferences();
  refreshShellControlEnvironment();
}

const SHELL_CONTROL_CHOICES = Object.freeze({
  theme: [["auto", "Системная"], ["light", "MORA Light"], ["dark", "MORA Dark"]],
  layout: [["auto", "Авто"], ["mobile", "Mobile"], ["tablet", "Tablet"], ["desktop", "Desktop"]],
  density: [["auto", "Авто"], ["compact", "Компактная"], ["comfortable", "Комфортная"], ["relaxed", "Свободная"]],
  navigation: [["auto", "Авто"], ["classic", "Классическая"], ["rail", "Боковая"], ["bottom", "Нижняя"]],
  windowing: [["auto", "Авто"], ["single", "Одно окно"], ["tiled", "Плитка"], ["floating", "Свободные окна"]],
  material: [["auto", "Авто"], ["glass", "Стекло"], ["matte", "Матовая"], ["solid", "Сплошная"]],
  motion: [["system", "Система"], ["full", "Полная"], ["reduced", "Сниженная"]],
  wallpaper: [["auto", "Авто"], ["xp", "XP Blue"], ["graphite", "Графит"], ["field", "Field"], ["minimal", "Чистая"]],
  icons: [["auto", "Авто"], ["classic", "Классика"], ["outline", "Контур"], ["solid", "Заливка"], ["minimal", "Минимум"]],
  typography: [["auto", "Авто"], ["compact", "Компактная"], ["standard", "Стандарт"], ["large", "Крупная"]],
  windowChrome: [["auto", "Авто"], ["classic", "Классическая"], ["minimal", "Минимальная"], ["compact", "Компактная"]],
  dockPosition: [["auto", "Авто"], ["bottom", "Снизу"], ["left", "Слева"], ["right", "Справа"], ["top", "Сверху"]],
  dockSize: [["auto", "Авто"], ["compact", "Маленькая"], ["standard", "Стандарт"], ["large", "Крупная"]],
  inputMode: [["auto", "Авто"], ["touch", "Сенсор"], ["pointer", "Указатель"], ["hybrid", "Смешанный"]]
});

const SHELL_FIELD_LABELS = Object.freeze({
  theme: "Тема",
  layout: "Компоновка",
  density: "Плотность",
  navigation: "Навигация",
  windowing: "Окна",
  material: "Материалы",
  motion: "Движение",
  wallpaper: "Обои",
  icons: "Иконки",
  typography: "Типографика",
  windowChrome: "Оформление окон",
  dockPosition: "Положение панели",
  dockSize: "Размер панели",
  inputMode: "Режим ввода"
});

const SHELL_PROFILE_LABELS = Object.freeze({
  classic: "Classic XP",
  tactical: "Tactical",
  explorer: "Explorer",
  sovereign: "Sovereign"
});

function shellChoiceGroup(field) {
  const selected = shellControlConfig.selections[field];
  const choices = SHELL_CONTROL_CHOICES[field] || [];
  const lockButton = '<button type="button" class="shell-lock-button" data-shell-lock="' + field +
    '" aria-pressed="' + String(shellControlConfig.locks.includes(field)) + '" aria-label="Закрепить настройку ' +
    SHELL_FIELD_LABELS[field] + '">' + (shellControlConfig.locks.includes(field) ? "Закреплено" : "Авто") + '</button>';
  return '<section class="shell-control-group"><div class="shell-control-group-head"><div><strong>' +
    SHELL_FIELD_LABELS[field] + '</strong><small>' + (resolvedShellControl[field] || "—") +
    ' · ' + (resolvedShellControl.sourceByField[field] === "manual" ? "ручное" : "автоматическое") +
    '</small></div>' + (shellControlConfig.mode === "hybrid" ? lockButton : '') + '</div>' +
    '<div class="shell-choice-list" role="group" aria-label="' + SHELL_FIELD_LABELS[field] + '">' +
    choices.map(([value, label]) => '<button type="button" class="shell-choice' +
      (selected === value ? ' is-selected' : '') + '" data-shell-field="' + field +
      '" data-shell-value="' + value + '" aria-pressed="' + String(selected === value) + '">' +
      label + '</button>').join("") + '</div></section>';
}

function shellControlPanelMarkup() {
  const modeChoices = [["auto", "Автоматически"], ["hybrid", "Смешанно"], ["manual", "Вручную"]];
  const profileCopy = {
    classic: "Голубая глубина, чистые панели и объёмная ясность Windows XP.",
    tactical: "Графит, сталь и строгая инженерная геометрия.",
    explorer: "Навигация, природные оттенки и исследовательская подача.",
    sovereign: "Сдержанная композиция, контраст и глубокий красный акцент."
  };
  return '<section class="mora-shell-control" aria-labelledby="mora-shell-control-title">' +
    '<div class="shell-control-heading"><div><p class="window-kicker">MORA · SHELL ORCHESTRATOR</p>' +
    '<h3 id="mora-shell-control-title">Контроль оболочки</h3><p>Один визуальный язык для Desktop, Mobile и Tablet. Перестроение применяется к оболочке, не меняя системные службы или оборудование.</p></div>' +
    '<span class="shell-live-indicator">LOCAL</span></div>' +
    '<div class="shell-control-group"><div class="shell-control-group-head"><div><strong>Режим управления</strong><small>Автоматически, вручную или с фиксацией отдельных слоёв</small></div></div>' +
    '<div class="shell-choice-list shell-mode-list" role="group" aria-label="Режим управления">' +
    modeChoices.map(([value, label]) => '<button type="button" class="shell-choice' +
      (shellControlConfig.mode === value ? ' is-selected' : '') + '" data-shell-mode="' + value +
      '" aria-pressed="' + String(shellControlConfig.mode === value) + '">' + label + '</button>').join("") +
    '</div></div>' +
    '<div class="shell-control-group"><div class="shell-control-group-head"><div><strong>Визуальный профиль MORA</strong><small>' +
    (profileCopy[shellControlConfig.profile] || "") + '</small></div></div>' +
    '<div class="shell-profile-grid">' +
    Object.entries(SHELL_PROFILE_LABELS).map(([value, label]) => '<button type="button" class="shell-profile-card profile-' + value +
      (shellControlConfig.profile === value ? ' is-selected' : '') + '" data-shell-profile="' + value +
      '" aria-pressed="' + String(shellControlConfig.profile === value) + '"><strong>' + label +
      '</strong><span>' + profileCopy[value] + '</span></button>').join("") +
    '</div></div>' +
    '<div class="shell-control-grid">' +
    SHELL_CONTROL_FIELDS.map(shellChoiceGroup).join("") +
    '</div>' +
    (shellControlConfig.mode === "hybrid"
      ? '<div class="shell-control-note">В режиме «Смешанно» нажмите «Закрепить» у параметров, которые автоматике нельзя менять. Остальные слои продолжат адаптироваться.</div>'
      : '') +
    '<div class="shell-resolved-state" data-shell-resolved role="status" aria-live="polite"></div>' +
    '<div class="shell-control-actions"><button type="button" class="action-button" data-shell-action="reset">Сбросить к Auto</button>' +
    '<button type="button" class="subtle-button" data-shell-action="export">Экспорт</button>' +
    '<button type="button" class="subtle-button" data-shell-action="import">Импорт</button>' +
    '<input type="file" data-shell-import accept="application/json,.json" hidden></div>' +
    '<p class="shell-control-boundary">Автоперестройка MORA работает на уровне интерфейса. Реальное переключение системной сессии, композитора, драйверов и служб требует отдельного нативного capability-контракта DAK и здесь не имитируется.</p>' +
    '</section>';
}

function refreshShellControlEnvironment() {
  shellControlEnvironment = detectShellEnvironment(window);
  shellControlEnvironment.powerSave = preferences.powerProfile === "saver";
  resolvedShellControl = resolveShellControlConfig(shellControlConfig, shellControlEnvironment);
  applyResolvedShellConfig(document.documentElement, resolvedShellControl);
}

function applyShellControlChange(patch, message) {
  const next = updateShellControlConfig(shellControlConfig, patch);
  const persisted = saveShellControlConfig(next);
  shellControlConfig = next;
  refreshShellControlEnvironment();
  updateWorkspacePanel();
  showToast(message + (persisted ? " · сохранено" : " · действует до закрытия сессии"));
}

function updateShellControlPanel() {
  const panel = windowLayer.querySelector('[data-window="workspace"]');
  if (!panel) return;
  panel.querySelectorAll("[data-shell-mode]").forEach((button) => {
    const active = button.dataset.shellMode === shellControlConfig.mode;
    button.classList.toggle("is-selected", active);
    button.setAttribute("aria-pressed", String(active));
  });
  panel.querySelectorAll("[data-shell-profile]").forEach((button) => {
    const active = button.dataset.shellProfile === shellControlConfig.profile;
    button.classList.toggle("is-selected", active);
    button.setAttribute("aria-pressed", String(active));
  });
  panel.querySelectorAll("[data-shell-field]").forEach((button) => {
    const active = button.dataset.shellValue === shellControlConfig.selections[button.dataset.shellField];
    button.classList.toggle("is-selected", active);
    button.setAttribute("aria-pressed", String(active));
  });
  panel.querySelectorAll("[data-shell-lock]").forEach((button) => {
    const active = shellControlConfig.locks.includes(button.dataset.shellLock);
    button.classList.toggle("is-selected", active);
    button.setAttribute("aria-pressed", String(active));
    button.textContent = active ? "Закреплено" : "Авто";
  });
  const status = panel.querySelector("[data-shell-resolved]");
  if (status) {
    const labels = {
      theme: resolvedShellControl.theme === "light" ? "MORA Light" : "MORA Dark",
      layout: resolvedShellControl.layout,
      density: resolvedShellControl.density,
      navigation: resolvedShellControl.navigation,
      windowing: resolvedShellControl.windowing,
      material: resolvedShellControl.material,
      motion: resolvedShellControl.motion,
      wallpaper: resolvedShellControl.wallpaper,
      icons: resolvedShellControl.icons,
      typography: resolvedShellControl.typography,
      windowChrome: resolvedShellControl.windowChrome,
      dockPosition: resolvedShellControl.dockPosition,
      dockSize: resolvedShellControl.dockSize,
      inputMode: resolvedShellControl.inputMode
    };
    status.textContent = "Сейчас: " + Object.entries(labels).map(([key, value]) =>
      SHELL_FIELD_LABELS[key] + " — " + value
    ).join(" · ") + " · окно " + Math.round(shellControlEnvironment.width) + " px";
  }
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
    } else if (action.type === "set" && action.setting === "reducedTransparency") {
      preferences.appearance.reducedTransparency = action.value === true;
    }
  }

  persistPreferences();
  pendingIntentPlan = null;
  const agentWindow = windowLayer.querySelector('[data-window="mora-ai"]');
  if (agentWindow) {
    renderIntentPlan(agentWindow, null);
    agentWindow.querySelector("[data-intent-status]").textContent = "Подтверждённые локальные настройки применены.";
  }
  for (const appId of appsToOpen) openApp(appId);
  showToast("План DAK выполнен");
}

function setRecoveryStatus(message) {
  const status = windowLayer.querySelector('[data-window="updates"] [data-recovery-status]');
  if (status) status.textContent = message;
}

function updateSecurityPanel() {
  const panel = windowLayer.querySelector('[data-window="security"]');
  if (!panel) return;
  panel.querySelectorAll("[data-capability]").forEach((button) => {
    const enabled = preferences.permissions[button.dataset.capability] === true;
    button.setAttribute("aria-pressed", String(enabled));
    button.textContent = enabled ? "Разрешено в профиле" : "Запрещено";
  });
}

function updateWorkspacePanel() {
  const panel = windowLayer.querySelector('[data-window="workspace"]');
  if (!panel) return;
  const localeSelect = panel.querySelector("[data-locale-select]");
  if (localeSelect) localeSelect.value = currentLocale;
  panel.querySelectorAll("[data-power-profile]").forEach((button) => {
    const active = button.dataset.powerProfile === preferences.powerProfile;
    button.classList.toggle("active", active);
    button.setAttribute("aria-pressed", String(active));
  });
  panel.querySelectorAll("[data-density]").forEach((button) => {
    const active = button.dataset.density === preferences.appearance.density;
    button.classList.toggle("active", active);
    button.setAttribute("aria-pressed", String(active));
  });
  panel.querySelectorAll("[data-theme-mode]").forEach((button) => {
    const active = button.dataset.themeMode === preferences.appearance.theme;
    button.classList.toggle("active", active);
    button.setAttribute("aria-pressed", String(active));
  });
  panel.querySelectorAll("[data-setting]").forEach((button) => {
    const enabled = button.dataset.setting === "focusMode"
      ? preferences.focusMode
      : button.dataset.setting === "reducedTransparency"
        ? preferences.appearance.reducedTransparency
        : preferences.appearance.reducedMotion;
    button.setAttribute("aria-pressed", String(enabled));
    button.textContent = enabled
      ? (isChinese() ? "已开启" : "Включено")
      : (isChinese() ? "已关闭" : "Выключено");
  });
  updateShellControlPanel();
}


const EXTENSION_STORAGE_PREFIX = "dakos.mora.extension.";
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
    case "aether-win03":
      return createAetherWin03Markup();
    case "sestem":
      return '<p class="window-kicker">SESTEM · ОБЗОР СИСТЕМЫ</p><h2 class="window-heading">Состояние DAK</h2>' +
        '<div class="extension-status-grid"><div class="extension-status-card"><strong>Mora Desktop</strong><span>Браузерная оболочка · активна</span></div>' +
        '<div class="extension-status-card"><strong>Контракты ядра</strong><span>Reaper reference runtime · проверяемая политика</span></div>' +
        '<div class="extension-status-card"><strong>DAKBridge</strong><span>Инспекция и планы запуска · без выполнения</span></div>' +
        '<div class="extension-status-card"><strong>Native boot</strong><span>Нативный загрузочный образ ещё не готов</span></div></div>' +
        '<div class="approval-actions"><button class="action-button" data-app="workspace">Открыть Control</button><button class="subtle-button" data-app="security">Открыть Sentinel</button></div>' +
        '<p class="window-copy">Панель показывает подтверждённую зрелость компонентов. Она не читает аппаратные датчики и не выдаёт статус оболочки за состояние ядра.</p>';
    case "setupup": {
      let complete = false;
      try { complete = Boolean(localStorage.getItem("dakos.mora.setupup.v1")); } catch {}
      return '<p class="window-kicker">SETUPUP · МАСТЕР MORA</p><h2 class="window-heading">Настройте рабочее пространство</h2>' +
        '<p class="window-copy">Отметьте завершение локальной настройки. Установка ОС, разметка диска и настройка загрузчика здесь не выполняются.</p>' +
        '<div class="setting-block"><strong>Цветовая схема</strong><span>Единая палитра DAK: чёрный, белый и жёлтый.</span></div><div class="approval-actions"><button class="action-button" data-action="setup-complete">Завершить настройку</button></div>' +
        '<p class="extension-status" data-setup-status>' + (complete ? 'Первичная настройка Mora уже завершена.' : 'Настройка ещё не завершена.') + '</p>';
    }
    case "orriganize":
      return localCollectionPanel("orriganize","ORRIGANIZE · ПОРЯДОК ДЕЛ","Проекты и задачи","Собирайте рабочие пункты и идеи в локальном списке. Gloverty остаётся отдельным центром автоматизаций; системное расписание и синхронизация не подключены.","Новая задача или проект","Добавить пункт");
    case "seamvault":
      return seamvaultPanelMarkup();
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
        const saved = JSON.parse(localStorage.getItem("dakos.mora.concrete-thump.v1") || "null");
        if (saved && Number.isInteger(saved.bpm) && saved.bpm >= 40 && saved.bpm <= 240 &&
            Number.isInteger(saved.swing) && saved.swing >= 50 && saved.swing <= 75) ({bpm,swing} = saved);
      } catch {}
      return '<p class="window-kicker">CONCRETE THUMP · RHYTHM LAB</p><h2 class="window-heading">Ритмический профиль</h2>' +
        '<div class="extension-range-row"><div class="extension-range-heading"><label for="beat-bpm">Темп</label><output data-beat-value="bpm">' + bpm + ' BPM</output></div>' +
        '<input id="beat-bpm" type="range" min="40" max="240" value="' + bpm + '" data-beat-range="bpm"></div>' +
        '<div class="extension-range-row"><div class="extension-range-heading"><label for="beat-swing">Swing</label><output data-beat-value="swing">' + swing + '%</output></div>' +
        '<input id="beat-swing" type="range" min="50" max="75" value="' + swing + '" data-beat-range="swing"></div>' +
        '<button class="action-button" data-action="save-beat-profile">Сохранить профиль</button>' +
        '<button class="subtle-button" data-action="export-beat-profile">Экспорт JSON</button>' +
        '<button class="subtle-button" data-action="export-prompt">Экспорт промпта</button>' +
        '<button class="subtle-button" data-action="export-reaper-grid">Экспорт сетки Reaper</button>' +
        '</div>' +
        '<p class="extension-status" data-beat-status>Профиль хранится локально. В JSON сохраняются параметры и метаданные, но не сами аудиофайлы.</p>' +
        '</section></div>';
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
      return renderBaseAppPanel(appId) || extensionPanelMarkup(appId);
  }
}



function seamvaultPanelMarkup() {
  const copy = isChinese() ? {
    kicker: "SEAMVAULT · SEALED COMMITMENTS",
    title: "带有证据的承诺",
    intro: "承诺以不可变契约保存。每个契约在履行前都要经过校验；完成必须附带证据。",
    create: "创建契约草稿",
    titleLabel: "承诺内容",
    weight: "权重",
    deadline: "截止节拍",
    dependencies: "依赖的已封存契约",
    add: "创建草稿",
    tick: "推进一个节拍",
    export: "导出 .svl",
    import: "导入 .svl",
    graph: "因果图与契约状态",
    tickLabel: "当前节拍",
    score: "已履行权重",
    count: "契约数量",
    status: "数据只保存在此设备的浏览器配置中。",
    integrity: "SHA-256 只验证文件完整性，不证明作者身份。设备同步、后台提醒和系统服务尚未连接。"
  } : {
    kicker: "SEAMVAULT · SEALED COMMITMENTS",
    title: "Обязательства с доказательствами",
    intro: "Решения хранятся как запечатанные контракты. Перед исполнением каждый пакт проходит проверку; завершение требует доказательства.",
    create: "Новый пакт",
    titleLabel: "Формулировка обязательства",
    weight: "Вес",
    deadline: "Дедлайн (такт)",
    dependencies: "Зависит от запечатанных пактов",
    add: "Создать черновик",
    tick: "Следующий такт",
    export: "Экспорт .svl",
    import: "Импорт .svl",
    graph: "Граф причинности и состояние пактов",
    tickLabel: "Текущий такт",
    score: "Вес исполненных",
    count: "Всего пактов",
    status: "Журнал хранится только в локальном профиле этого устройства.",
    integrity: "SHA-256 проверяет целостность файла, но не подтверждает автора. Синхронизация устройств, фоновые напоминания и системный сервис не подключены."
  };
  return '<div class="seamvault-panel">' +
    '<p class="window-kicker">' + copy.kicker + '</p><h2 class="window-heading">' + copy.title + '</h2>' +
    '<p class="window-copy">' + copy.intro + '</p>' +
    '<div class="seamvault-summary">' +
      '<div class="seamvault-stat"><span>' + copy.tickLabel + '</span><strong data-seamvault-tick>0</strong></div>' +
      '<div class="seamvault-stat"><span>' + copy.score + '</span><strong data-seamvault-score>0</strong></div>' +
      '<div class="seamvault-stat"><span>' + copy.count + '</span><strong data-seamvault-count>0</strong></div>' +
    '</div>' +
    '<div class="seamvault-layout">' +
      '<section class="seamvault-create"><h3>' + copy.create + '</h3>' +
        '<form data-seamvault-create>' +
          '<label>' + copy.titleLabel + '<input name="title" maxlength="120" required autocomplete="off"></label>' +
          '<div class="seamvault-fields">' +
            '<label>' + copy.weight + '<input name="weight" type="number" min="1" max="100" step="1" value="50" required></label>' +
            '<label>' + copy.deadline + '<input name="deadlineTick" type="number" min="1" step="1" value="5" required></label>' +
          '</div>' +
          '<label>' + copy.dependencies + '<select name="dependencies" data-seamvault-dependencies multiple size="3"></select></label>' +
          '<button class="action-button" type="submit">' + copy.add + '</button>' +
        '</form>' +
      '</section>' +
      '<section class="seamvault-graph"><h3>' + copy.graph + '</h3><ol data-seamvault-pacts class="seamvault-pacts" aria-live="polite"></ol></section>' +
    '</div>' +
    '<div class="seamvault-toolbar">' +
      '<button class="action-button" type="button" data-seamvault-tick>' + copy.tick + '</button>' +
      '<button class="subtle-button" type="button" data-seamvault-export>' + copy.export + '</button>' +
      '<label class="file-picker">' + copy.import + '<input type="file" accept=".svl,application/json" data-seamvault-import></label>' +
    '</div>' +
    '<p class="seamvault-status" data-seamvault-status role="status" aria-live="polite">' + copy.status + '</p>' +
    '<p class="window-copy seamvault-integrity">' + copy.integrity + '</p>' +
  '</div>';
}

function initializeSeamvaultPanel(owner) {
  const form = owner.querySelector("[data-seamvault-create]");
  const pactsList = owner.querySelector("[data-seamvault-pacts]");
  const dependencies = owner.querySelector("[data-seamvault-dependencies]");
  const status = owner.querySelector("[data-seamvault-status]");
  const tickButton = owner.querySelector("[data-seamvault-tick]");
  const exportButton = owner.querySelector("[data-seamvault-export]");
  const importInput = owner.querySelector("[data-seamvault-import]");
  if (!form || !pactsList || !dependencies || !status || !tickButton || !exportButton || !importInput) return;

  const storageKey = "dak.mora.seamvault.v1";
  let ledger = createLedger();
  let storageBlocked = false;
  try {
    const saved = localStorage.getItem(storageKey);
    if (saved) {
      const parsed = JSON.parse(saved);
      const checked = validateLedger(parsed);
      if (!checked.ok) throw new Error(checked.error.message);
      ledger = parsed;
    } else {
      localStorage.setItem(storageKey, JSON.stringify(ledger));
    }
  } catch (error) {
    storageBlocked = true;
    status.textContent = "Локальный журнал недоступен или повреждён: " + (error.message || "ошибка хранилища") + ". Исправьте хранилище или импортируйте проверенную капсулу.";
  }

  function saveLedger() {
    try {
      const checked = validateLedger(ledger);
      if (!checked.ok) throw new Error(checked.error.message);
      const serialized = JSON.stringify(ledger);
      if (new TextEncoder().encode(serialized).byteLength > 4 * 1024 * 1024) {
        throw new Error("Локальный журнал превысил предел 4 MiB.");
      }
      localStorage.setItem(storageKey, serialized);
      storageBlocked = false;
      status.textContent = "Изменения сохранены в локальном хранилище DAK.";
      return true;
    } catch (error) {
      storageBlocked = true;
      status.textContent = "Не удалось сохранить журнал: " + (error.message || "ошибка хранилища");
      return false;
    }
  }

  function makeText(tag, className, value) {
    const element = document.createElement(tag);
    if (className) element.className = className;
    element.textContent = value;
    return element;
  }

  function render() {
    const score = ledgerScore(ledger);
    owner.querySelector("[data-seamvault-tick]").textContent = String(ledger[2]);
    owner.querySelector("[data-seamvault-score]").textContent = score.ok ? String(score.value) : "—";
    owner.querySelector("[data-seamvault-count]").textContent = String(ledger[3].length);
    dependencies.replaceChildren();
    ledger[3].filter((pact) => pact[5]).forEach((pact) => {
      const option = document.createElement("option");
      option.value = pact[1];
      option.textContent = pact[1] + " · " + pact[2];
      dependencies.append(option);
    });

    pactsList.replaceChildren();
    if (ledger[3].length === 0) {
      pactsList.append(makeText("li", "seamvault-empty", "Пока нет пактов. Создайте черновик, затем отдельно запечатайте его."));
    }
    ledger[3].forEach((pact) => {
      const state = pactState(ledger, pact);
      const item = document.createElement("li");
      item.className = "seamvault-node";
      const heading = document.createElement("div");
      heading.className = "seamvault-node-heading";
      heading.append(makeText("strong", "", pact[2]), makeText("span", "seamvault-state seamvault-state-" + state, state.toUpperCase()));
      item.append(heading);
      item.append(makeText("p", "seamvault-node-meta",
        pact[1] + " · вес " + pact[3] + " · дедлайн " + pact[4] + " · такт " + ledger[2]));
      if (pact[7].length) {
        item.append(makeText("p", "seamvault-node-dependencies", "Зависит от: " + pact[7].join(", ")));
      }
      if (state === "draft") {
        const seal = document.createElement("button");
        seal.type = "button";
        seal.className = "action-button";
        seal.dataset.seamvaultSeal = pact[1];
        seal.textContent = "Запечатать условия";
        item.append(seal);
      } else if (state === "sealed") {
        const evidenceForm = document.createElement("form");
        evidenceForm.className = "seamvault-evidence-form";
        evidenceForm.dataset.seamvaultEvidenceForm = pact[1];
        const evidence = document.createElement("input");
        evidence.name = "evidence";
        evidence.maxLength = 4096;
        evidence.required = true;
        evidence.autocomplete = "off";
        evidence.placeholder = "Доказательство исполнения";
        const fulfill = document.createElement("button");
        fulfill.type = "submit";
        fulfill.className = "subtle-button";
        fulfill.textContent = "Подтвердить исполнение";
        evidenceForm.append(evidence, fulfill);
        item.append(evidenceForm);
      } else if (state === "fulfilled") {
        const result = ledger[4].find((entry) => entry[1] === pact[1]);
        item.append(makeText("p", "seamvault-evidence", "Доказательство: " + result[4]));
      } else {
        item.append(makeText("p", "seamvault-expired", "Дедлайн прошёл. Пакт недействителен."));
      }
      pactsList.append(item);
    });

    form.querySelectorAll("input,select,button").forEach((control) => {
      control.disabled = storageBlocked;
    });
    tickButton.disabled = storageBlocked;
    exportButton.disabled = !validateLedger(ledger).ok;
  }

  form.addEventListener("submit", (event) => {
    event.preventDefault();
    if (storageBlocked) return;
    const data = new FormData(form);
    const title = String(data.get("title") || "").trim();
    const weight = Number(data.get("weight"));
    const deadlineTick = Number(data.get("deadlineTick"));
    const selectedDependencies = Array.from(dependencies.selectedOptions, (option) => option.value);
    const drafted = forgePact({
      id: nextPactId(ledger),
      title,
      weight,
      deadlineTick,
      originSeed: ledger[1],
      dependencies: selectedDependencies
    });
    if (!drafted.ok) {
      status.textContent = drafted.error.message;
      return;
    }
    const registered = registerPact(ledger, drafted.value);
    if (!registered.ok) {
      status.textContent = registered.error.message;
      return;
    }
    const previous = ledger;
    ledger = registered.value;
    if (!saveLedger()) {
      ledger = previous;
      render();
      return;
    }
    form.reset();
    form.elements.weight.value = "50";
    form.elements.deadlineTick.value = String(Math.max(5, ledger[2] + 1));
    render();
  });

  pactsList.addEventListener("click", (event) => {
    const button = event.target.closest("[data-seamvault-seal]");
    if (!button || storageBlocked) return;
    const sealed = sealLedgerPact(ledger, button.dataset.seamvaultSeal);
    if (!sealed.ok) {
      status.textContent = sealed.error.message;
      return;
    }
    const previous = ledger;
    ledger = sealed.value;
    if (!saveLedger()) ledger = previous;
    render();
  });

  pactsList.addEventListener("submit", (event) => {
    const evidenceForm = event.target.closest("[data-seamvault-evidence-form]");
    if (!evidenceForm || storageBlocked) return;
    event.preventDefault();
    const evidence = String(new FormData(evidenceForm).get("evidence") || "").trim();
    const fulfilled = fulfillLedgerPact(ledger, evidenceForm.dataset.seamvaultEvidenceForm, evidence);
    if (!fulfilled.ok) {
      status.textContent = fulfilled.error.message;
      return;
    }
    const previous = ledger;
    ledger = fulfilled.value;
    if (!saveLedger()) ledger = previous;
    render();
  });

  tickButton.addEventListener("click", () => {
    if (storageBlocked) return;
    const advanced = advanceTick(ledger);
    if (!advanced.ok) {
      status.textContent = advanced.error.message;
      return;
    }
    const previous = ledger;
    ledger = advanced.value;
    if (!saveLedger()) ledger = previous;
    render();
  });

  exportButton.addEventListener("click", async () => {
    const capsule = await exportCapsule(ledger);
    if (!capsule.ok) {
      status.textContent = capsule.error.message;
      return;
    }
    const url = URL.createObjectURL(new Blob([capsule.value], { type: "application/json" }));
    const anchor = document.createElement("a");
    anchor.href = url;
    anchor.download = "seamvault-" + ledger[1] + ".svl";
    document.body.append(anchor);
    anchor.click();
    anchor.remove();
    URL.revokeObjectURL(url);
    status.textContent = "Капсула .svl сформирована. SHA-256 проверяет целостность, но не авторство.";
  });

  importInput.addEventListener("change", async () => {
    const file = importInput.files && importInput.files[0];
    if (!file) return;
    if (file.size > 16 * 1024 * 1024) {
      status.textContent = "Капсула превышает предел 16 MiB.";
      importInput.value = "";
      return;
    }
    const imported = await importCapsule(await file.text());
    if (!imported.ok) {
      status.textContent = imported.error.message;
      importInput.value = "";
      return;
    }
    if (!window.confirm("Заменить текущий локальный журнал данными проверенной капсулы?")) {
      importInput.value = "";
      return;
    }
    const previous = ledger;
    ledger = imported.value;
    if (!saveLedger()) ledger = previous;
    else status.textContent = "Капсула проверена и импортирована. Подлинность автора не подтверждается.";
    render();
    importInput.value = "";
  });

  render();
}

function commonsPanelMarkup() {
  const filters = MORA_COMMONS_CATEGORIES.map((category) =>
    '<button class="commons-filter" type="button" data-commons-filter="' + category.id +
    '" aria-pressed="false">' + category.title + '</button>'
  ).join("");
  const escapeMarkup = (value) => String(value).replace(/[&<>"']/gu, (character) => ({
    "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;", "'": "&#39;"
  })[character]);
  const defaultComponents = new Set(["text.editor", "audio.editor", "translation.workspace"]);
  const componentOptions = Object.entries(JORA_COMPONENTS).map(([id, component]) =>
    '<label class="jora-option"><input type="checkbox" data-jora-component="' +
    escapeMarkup(id) + '"' + (defaultComponents.has(id) ? " checked" : "") +
    '><span><strong>' + escapeMarkup(component.label) + '</strong><small>' +
    escapeMarkup(component.description) + '</small></span></label>'
  ).join("") || '<p class="jora-copy">Модуль фабрики Jora не подключён в этой сборке. Остальные приложения Mora работают независимо.</p>';

  return '<p class="window-kicker">JORA · ЕДИНЫЙ МАГАЗИН И ФАБРИКА ПРИЛОЖЕНИЙ</p>' +
    '<h2 class="window-heading">Соберите приложение из возможностей</h2>' +
    '<p class="commons-intro">Выбирайте готовые продуктовые концепции в каталоге или объединяйте функциональные модули в собственное приложение. Jora разрешает зависимости и готовит проект на Reaper.</p>' +
    '<section class="jora-factory" aria-labelledby="jora-factory-title">' +
      '<div class="jora-section-head"><span class="jora-kicker">JORA</span><span class="jora-status">Reaper · flow</span></div>' +
      '<h3 id="jora-factory-title">Формула вашего приложения</h3>' +
      '<p class="jora-copy">21 базовый пакет возможностей. Компонуйте формулу от одной до 24 позиций; большие графы автоматически группируются по доменам.</p>' +
      '<fieldset class="jora-fieldset"><legend>Функциональные модули</legend>' +
        componentOptions +
      '</fieldset>' +
      '<div class="jora-settings">' +
        '<label class="jora-label">Название приложения <input type="text" maxlength="80" pattern="^(?!.*[Jj][Oo][Rr][Aa]).+$" title="Название приложения не должно содержать Jora — это имя платформы" data-jora-app-name placeholder="Например, Sonaris" autocomplete="off"></label>' +
        '<label class="jora-label">Стиль описания <select data-jora-name-style><option value="compact">Краткий</option><option value="balanced" selected>Сбалансированный</option><option value="descriptive">Подробный</option><option value="formula">Формульный</option></select></label>' +
        '<label class="jora-label">Основной язык <select data-jora-preferred><option value="en">English</option><option value="ru" selected>Русский</option><option value="uk">Українська</option><option value="most">MOST</option></select></label>' +
      '</div>' +
      '<fieldset class="jora-fieldset jora-locale-fieldset"><legend>Языки интерфейса</legend>' +
        '<label class="jora-locale"><input type="checkbox" data-jora-locale="en" checked> EN</label>' +
        '<label class="jora-locale"><input type="checkbox" data-jora-locale="ru" checked> RU</label>' +
        '<label class="jora-locale"><input type="checkbox" data-jora-locale="uk" checked> UK</label>' +
        '<label class="jora-locale"><input type="checkbox" data-jora-locale="most" checked> MOST</label>' +
      '</fieldset>' +
      '<fieldset class="jora-fieldset jora-target-fieldset"><legend>Дополнительные языки исходников</legend>' +
        '<label class="jora-option"><input type="checkbox" data-jora-target="java"><span><strong>Java</strong><small>Адаптер генерации ожидает реализации</small></span></label>' +
        '<label class="jora-option"><input type="checkbox" data-jora-target="kotlin"><span><strong>Kotlin</strong><small>Адаптер генерации ожидает реализации</small></span></label>' +
        '<label class="jora-option"><input type="checkbox" data-jora-target="python"><span><strong>Python</strong><small>Адаптер генерации ожидает реализации</small></span></label>' +
        '<label class="jora-option"><input type="checkbox" data-jora-target="typescript"><span><strong>TypeScript</strong><small>Адаптер генерации ожидает реализации</small></span></label>' +
        '<label class="jora-option"><input type="checkbox" data-jora-target="rust"><span><strong>Rust</strong><small>Адаптер генерации ожидает реализации</small></span></label>' +
        '<label class="jora-option"><input type="checkbox" data-jora-target="c"><span><strong>C</strong><small>Адаптер генерации ожидает реализации</small></span></label>' +
      '</fieldset>' +
      '<fieldset class="jora-fieldset jora-graph-fieldset"><legend>Архитектура графа приложения</legend>' +
        '<div class="jora-graph-settings">' +
          '<label class="jora-label">Топология <select data-jora-topology>' +
            '<option value="auto" selected>Автоматический подбор</option>' +
            '<option value="layered">Многослойная</option>' +
            '<option value="pipeline">Последовательная</option>' +
            '<option value="hub_spoke">Общий координатор</option>' +
            '<option value="plugin_mesh">Сеть возможностей</option>' +
            '<option value="event_driven">Событийная</option>' +
            '<option value="hybrid">Гибридная</option>' +
          '</select></label>' +
          '<label class="jora-label">Цель архитектуры <select data-jora-objective>' +
            '<option value="balanced" selected>Сбалансированная</option>' +
            '<option value="low_latency">Минимальная задержка</option>' +
            '<option value="modularity">Модульность</option>' +
            '<option value="extensibility">Расширяемость</option>' +
            '<option value="minimal_complexity">Минимальная сложность</option>' +
          '</select></label>' +
          '<label class="jora-label">Количество вариантов <select data-jora-variants><option value="1">1</option><option value="2">2</option><option value="3">3</option><option value="4" selected>4</option><option value="5">5</option><option value="6">6</option></select></label>' +
        '</div>' +
        '<label class="jora-label">Степень архитектурной вариативности <span data-jora-variation-value>50%</span><input type="range" min="0" max="100" step="5" value="50" data-jora-variation></label>' +
        '<label class="jora-label">Seed графов (необязательно) <input type="text" maxlength="64" data-jora-graph-seed placeholder="Автоматически из формулы и параметров"></label>' +
        '<p class="jora-copy">Jora строит несколько графов с разными способами соединения модулей. Жёсткие зависимости остаются ацикличными; обратные события допускаются только через асинхронную шину.</p>' +
      '</fieldset>' +
      '<div class="jora-actions"><button class="action-button" type="button" data-action="jora-compose">Сформировать формулу</button><button class="subtle-button" type="button" data-action="jora-export" disabled>Экспортировать JSON</button></div>' +
      '<div class="jora-preview" data-jora-preview role="status" aria-live="polite" aria-atomic="true">Выберите модули и сформируйте комбинацию. Jora предложит имя и покажет итоговую формулу.</div>' +
      '<p class="jora-footnote">Экспорт создаёт запрос для локальной сборки. Браузерная Mora не запускает процессы на компьютере и не устанавливает приложения самостоятельно.</p>' +
      '<p class="jora-command">duckos jora build ./jora-request.json ./Jora</p>' +
    '</section>' +
    '<div class="jora-catalog-heading"><div><span class="jora-kicker">CURATED CATALOGUE</span><h3>Каталог приложений</h3></div><span class="commons-count" data-commons-count aria-live="polite">Загрузка каталога</span></div>' +
    '<label class="commons-search"><span aria-hidden="true">⌕</span><input type="search" data-commons-search placeholder="Поиск по названию, функциям и ключевым словам" aria-label="Поиск приложений Jora"></label>' +
    '<div class="commons-filters" data-commons-filters aria-label="Категории приложений">' +
      '<button class="commons-filter" type="button" data-commons-filter="all" aria-pressed="true">Все приложения</button>' +
      filters +
    '</div>' +
    '<div class="commons-grid" data-commons-grid></div>' +
    '<section class="commons-detail" data-commons-detail aria-live="polite" hidden></section>' +
    '<p class="window-copy">Каталог сохраняет карточки и избранное локально. Публикация и установка требуют проверенных исполняемых модулей, подписанных пакетов и системного менеджера приложений.</p>';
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
const joraDrafts = new WeakMap();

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

  if (appDefinitions[app.id]) {
    const launch = makeCommonsText("button", "action-button commons-launch", "Открыть приложение");
    launch.type = "button";
    launch.dataset.commonsLaunch = app.id;
    detailPanel.appendChild(launch);
  }
  detailPanel.appendChild(makeCommonsText(
    "p",
    "commons-detail-status",
    "Статус: спецификация. Каталог Jora показывает продуктовые концепции; отдельный исполняемый модуль этого приложения ещё не подключён."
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
      return;
    }
    const launch = event.target.closest("[data-commons-launch]");
    if (launch && appDefinitions[launch.dataset.commonsLaunch]) {
      openApp(launch.dataset.commonsLaunch);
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
      source: "../projects/reaper/README.md", license: "../projects/reaper/LICENSE",
      build: "cmake -S projects/reaper -B build/reaper -DCMAKE_BUILD_TYPE=Release -DREAPER_BUILD_TESTS=ON",
      test: "ctest --test-dir build/reaper --output-on-failure", command: "release/bin/reaper-c"
    },
    pytyliki: {
      name: "Pytyliki", kind: "НАТИВНЫЙ C11 COMPUTE",
      summary: "Инструменты измерений, профилирования, системных отчётов и локальной диагностики.",
      boundary: "Пользовательский уровень. Инвентаризация хоста ограничена read-only операциями.",
      source: "../projects/pytyliki/README.md", license: "../projects/pytyliki/LICENSE",
      build: "cmake -S projects/pytyliki -B build/pytyliki -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON",
      test: "ctest --test-dir build/pytyliki --output-on-failure", command: "release/bin/pytyliki"
    },
    oplague: {
      name: "OPlague", kind: "READ-ONLY DEVICE WORKBENCH",
      summary: "Инспекция устройств, PE/INF и driver package evidence, хешей и совместимости.",
      boundary: "Python/Tk user-space. Не устанавливает, не включает и не выгружает драйверы.",
      source: "../projects/oplague/README.md", license: "../projects/oplague/LICENSE",
      build: "python3 -m compileall -q projects/oplague/oplague_app.py projects/oplague/oplague",
      test: "cd projects/oplague && python3 -m unittest discover -s tests -v",
      command: "python3 projects/oplague/oplague_app.py"
    },
    ventusample: {
      name: "VentuSample", kind: "C++20 · C11 DSP · QT 6",
      summary: "Генерация и обработка сэмплов, WAV/MIDI, офлайн-DSP и локальные пресеты.",
      boundary: "Пользовательский аудиосервис, offline-by-default. Не заменяет kernel audio/driver stack.",
      source: "../projects/ventusample/README.md", license: "../projects/ventusample/LICENSE",
      build: "cmake -S projects/ventusample -B build/ventusample -DVENTU_BUILD_DESKTOP=ON -DVENTU_BUILD_TESTS=ON -DREAPER_SOURCE_DIR=$PWD/projects/reaper",
      test: "ctest --test-dir build/ventusample --output-on-failure", command: "release/bin/VentuSample"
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
    '<div class="system-notice"><span class="notice-dot"></span><span>Исполняемая точка: <code>' + project.command + '</code>. Mora показывает команду как справку и не запускает её.</span></div>' +
    '<div class="approval-actions"><a class="action-button" href="' + project.source + '" target="_blank" rel="noopener">Открыть локальный README</a>' +
    '<a class="subtle-button" href="' + project.license + '" target="_blank" rel="noopener">Лицензия</a></div>' +
    '<p class="window-copy">Внешнее выполнение отключено. Запускать host-программы следует вручную после проверки целевой платформы и разрешений.</p>';
}

function panelMarkup(appId) {
  const duckSystemMarkup = duckSystemPanelMarkup(appId);
  if (duckSystemMarkup) return duckSystemMarkup;
  const moraV3Markup = moraV3PanelMarkup(appId);
  if (moraV3Markup) return moraV3Markup;
  switch (appId) {
    case "news":
      return '<p class="window-kicker">ВЕЧЕРНИЙ КУРЬЕР · RSS / ATOM</p>' +
        '<h2 class="window-heading">Новости Украины и мира</h2>' +
        '<p class="window-copy">Локальная служба агрегирует только настроенные публичные HTTPS RSS/Atom-источники. Прочитанное и избранное хранятся в профиле браузера; полные материалы остаются у издателей.</p>' +
        '<div class="newsroom-embed" style="min-height:680px;overflow:hidden;border:1px solid var(--mora-border);border-radius:12px;background:#2e1c10">' +
        '<iframe title="Вечерний курьер — новостная лента" src="../../desktop/newsroom/index.html" loading="lazy" style="display:block;width:100%;height:680px;border:0"></iframe></div>' +
        '<p class="window-copy">Служба ленты работает отдельно на 127.0.0.1:8765. Если она не запущена, окно покажет инструкцию подключения и не подставит вымышленные новости. См. docs/NEWSROOM.md.</p>';
    case "cockos":
      return '<p class="window-kicker">АУДИОЦЕНТР · ДЕМО</p>' +
        '<h2 class="window-heading">Звук под контролем</h2>' +
        '<div class="control-row"><div class="control-copy"><strong>Системная громкость</strong><span>Общий уровень выхода</span></div><input type="range" min="0" max="100" value="72" data-range="volume"><span class="value-label" data-range-value="volume">72%</span></div>' +
        '<div class="control-row"><div class="control-copy"><strong>Микрофон</strong><span>Входной уровень</span></div><input type="range" min="0" max="100" value="58" data-range="mic"><span class="value-label" data-range-value="mic">58%</span></div>' +
        '<div class="control-row"><div class="control-copy"><strong>Запись</strong><span data-record-status>Готово к записи · 00:00</span></div><button class="action-button" data-action="record"><span class="record-dot"></span><span data-record-label>Начать запись</span></button></div>' +
        '<p class="window-copy">Показатели демонстрационные. Управление реальными аудиоустройствами появится через системный аудиосервис DAK.</p>';
    case "kavun":
      return '<p class="window-kicker">ГАЛЕРЕЯ · ДЕМОАЛЬБОМ</p><h2 class="window-heading">Сохранённые моменты</h2>' +
        '<div class="photo-grid">' +
        '<button class="photo-tile" data-photo="Закат над холмами">Закат над холмами</button><button class="photo-tile" data-photo="Лиловый горизонт">Лиловый горизонт</button><button class="photo-tile" data-photo="Тёплый берег">Тёплый берег</button>' +
        '<button class="photo-tile" data-photo="Тихий залив">Тихий залив</button><button class="photo-tile" data-photo="Старый город">Старый город</button><button class="photo-tile" data-photo="Вечерний свет">Вечерний свет</button></div>' +
        '<p class="window-copy" data-photo-status>Выберите плитку, чтобы отметить фотографию.</p>';
    case "kabon":
      return '<p class="window-kicker">KA-BON · ЛИЧНЫЙ БЮДЖЕТ</p>' +
        '<h2 class="window-heading">Распределение и планирование расходов</h2>' +
        embeddedPageMarkup("budget-planner") +
        '<p class="window-copy">Симулятор встроен в Ka-bon. Вводимые значения остаются в локальной странице; банковские счета и платёжные сервисы не подключены.</p>';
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
    case "potreby":
      return '<p class="window-kicker">POTREBY · DAK FIGHTING GAME</p>' +
        '<h2 class="window-heading">Выбери бойца и начни поединок</h2>' +
        embeddedPageMarkup("potreby-game") +
        '<p class="window-copy">Встроенный игровой режим: 15 бойцов с индивидуальной анимацией, 40 наследуемых техник, бой против CPU или локальный матч вдвоём. Нативная тактическая сборка с 22 аренами поставляется отдельно; её C++ runtime пока не синхронизирован с браузерной симуляцией. Сетевой режим не заявлен.</p>';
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
        '<div class="system-notice warning"><span class="notice-dot"></span><span>Прямой доступ Mora к PCI/GPU, установке драйверов, реестру, BIOS, IRQ/MSI, службам и сетевому стеку не включён. Нативный IPC DAK пока описан контрактом, но не реализован.</span></div>' +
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
        '<div class="setting-block"><strong>Команда запуска</strong><span>Откройте терминал установленной среды DAK и выполните: <code>dakos desktop gui</code>.</span></div>' +
        '<div class="setting-block"><strong>Безопасная организация</strong><span>Перенос выбранных файлов в Inbox без удаления и перезаписи; операции выполняются после подтверждения.</span></div>' +
        '<div class="setting-block"><strong>Автозагрузка</strong><span>Только текущий пользователь; отключение можно восстановить.</span></div>' +
        '<p class="window-copy">Браузерная DAK показывает только точку входа. Она не изображает системный монитор, оконный менеджер или привилегированный доступ.</p>';
    case "mora-commons":
      return commonsPanelMarkup();
    case "jora":
      return '<div data-jora-root></div>';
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
    case "klipot":
      return '<p class="window-kicker">KLIPOT · SECURITY CENTER</p>' +
        '<h2 class="window-heading">Единый центр защиты</h2>' +
        '<div class="security-summary"><strong>Одна картина безопасности</strong><span>Антивирус, сетевой экран, аудит и доверие к компонентам.</span></div>' +
        '<div class="device-list">' +
        '<div class="device-row"><span class="device-symbol">◈</span><div class="device-copy"><strong>Endpoint antivirus</strong><span>Microsoft Defender / ClamAV · локальный статус и сканирование</span></div><span class="device-state">HOST</span></div>' +
        '<div class="device-row"><span class="device-symbol">⌁</span><div class="device-copy"><strong>Firewall</strong><span>Windows Firewall / UFW / firewalld / nftables / PF</span></div><span class="device-state">HOST</span></div>' +
        '<div class="device-row"><span class="device-symbol">◇</span><div class="device-copy"><strong>Beelzebul · BAV</strong><span>66-rule audit, Java Guard и отчёты сканеров</span></div><span class="device-state">REPORT</span></div>' +
        '<div class="device-row"><span class="device-symbol">▣</span><div class="device-copy"><strong>OPlague</strong><span>Инвентаризация устройств, драйверов и подписей</span></div><span class="device-state">REPORT</span></div>' +
        '</div>' +
        '<div class="approval-actions"><button class="action-button" data-klipot-copy="python -m klipot status --json">Копировать проверку защиты</button>' +
        '<button class="subtle-button" data-klipot-copy="python -m klipot scan PATH --json">Команда сканирования</button>' +
        '<button class="subtle-button" data-klipot-copy="python -m klipot ingest bav-report.json beelzebul-report.json oplague-report.json">Свести отчёты модулей</button></div>' +
        '<p class="window-copy" data-klipot-status>Панель Mora не имеет прямого доступа к защитным службам. Команды запускаются локально через Klipot CLI; PATH и имена отчётов нужно заменить реальными путями.</p>' +
        '<p class="window-copy">Klipot v1 не меняет правила файервола, не удаляет файлы и не выполняет карантин. Недоступный провайдер остаётся UNKNOWN, а не CLEAR.</p>';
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
        '<div class="recovery-card"><strong>Точка восстановления Mora</strong><span data-recovery-status>' + recoveryStatus() + '</span>' +
        '<div class="approval-actions"><button class="action-button" data-action="save-recovery">Сохранить профиль</button>' +
        '<button class="subtle-button" data-action="restore-recovery">Восстановить</button></div></div>' +
        '<button class="wide-action" data-action="preview-update">Проверить план обновления</button>' +
        '<div class="intent-status" data-update-preview>Проверка только сформирует локальный план. Скачивания и установки не будет.</div>' +
        '<p class="window-copy">Сейчас сохраняются только настройки DAK в локальном хранилище браузера — не раздел ОС, приложения или пользовательские файлы.</p>';
    case "runtime":
      return '<p class="window-kicker">BRIDGE · WINDOWS COMPATIBILITY</p><h2 class="window-heading">Совместимость Windows-приложений</h2>' +
        '<p class="window-copy">Bridge проверяет выбранные EXE/DLL локально. В Mora доступна быстрая проверка заголовка; расширенный PE-анализ, список импортируемых DLL, профили приложений и диагностика доступны через инструменты DAK CLI.</p>' +
        '<label class="file-picker">Проверить EXE или DLL<input type="file" data-executable-file accept=".exe,.dll"></label>' +
        '<div class="inspection-report" data-runtime-report>Файл ещё не выбран.</div>' +
        '<div class="setting-block"><strong>Инструменты DAK</strong><span>После установки пакета dakos-build-tools в среде разработки:</span>' +
        '<div class="system-notice"><span class="notice-dot"></span><span>dakos inspect-pe ./game.exe — заголовки PE32/PE32+, секции и импортируемые DLL</span></div>' +
        '<div class="system-notice"><span class="notice-dot"></span><span>dakos prefix-create ./prefixes game --architecture x86_64 — отдельный профиль игры</span></div>' +
        '<div class="system-notice"><span class="notice-dot"></span><span>dakos compat-diagnose ./game.exe --prefix ./prefixes/game — поиск отсутствующих DLL</span></div>' +
        '<div class="system-notice"><span class="notice-dot"></span><span>dakos compat-plan ./game.exe --prefix ./prefixes/game — отчёт о блокерах запуска</span></div>' +
        '<div class="system-notice"><span class="notice-dot"></span><span>dakos bridge runtimes — поиск Wine, Proton, CrossOver, Bottles, Box64 и QEMU без запуска этих программ</span></div>' +
        '<div class="system-notice"><span class="notice-dot"></span><span>dakos bridge plan ./game.exe --purpose game --compat-data PATH — подготовка структуры команды Proton без её выполнения</span></div></div>' +
        '<div class="system-notice warning"><span class="notice-dot"></span><span>Реальный запуск EXE пока заблокирован: в DAK ещё нет NT process manager, Win32 API runtime и DirectX/Vulkan backend. Автозагрузка DLL, драйверов и обход античитов не выполняются.</span></div>' +
        '<p class="window-copy">Создание профиля пока формирует только изолированную структуру и manifest. Это фундамент совместимости, а не готовая замена Wine.</p>';
    case "settings":
      return '<div class="settings-loading" role="status">Загружается центр системных настроек…</div>';
    case "workspace":
      return '<p class="window-kicker">CONTROL · WORKSPACE</p><h2 class="window-heading">' + (currentLocale === "zh-CN" ? "DAK 工作空间" : "Рабочая среда DAK") + '</h2>' +
        '<div class="setting-block"><strong>' + (currentLocale === "zh-CN" ? "界面语言" : "Язык интерфейса") + '</strong><span>' + (currentLocale === "zh-CN" ? "独立的简体中文（普通话）或俄语界面配置。" : "Отдельная настройка русского или упрощённого китайского интерфейса.") + '</span>' +
        '<select class="locale-select" data-locale-select aria-label="Interface language"><option value="ru-RU"' + (currentLocale === "ru-RU" ? " selected" : "") + '>Русский</option><option value="zh-CN"' + (currentLocale === "zh-CN" ? " selected" : "") + '>简体中文（普通话）</option></select></div>' +
        '<div class="setting-block"><strong>' + (currentLocale === "zh-CN" ? "外观" : "Внешний вид") + '</strong><span>' + (currentLocale === "zh-CN" ? "MORA Light 或 MORA Dark" : "Единая система MORA: светлая или тёмная тема") + '</span><div class="profile-options"><button type="button" class="profile-option" data-theme-mode="dark" aria-pressed="' + String(preferences.appearance.theme === "dark") + '">MORA Dark</button><button type="button" class="profile-option" data-theme-mode="light" aria-pressed="' + String(preferences.appearance.theme === "light") + '">MORA Light</button></div></div>' +
        '<div class="setting-block"><strong>' + (currentLocale === "zh-CN" ? "资源配置" : "Профиль ресурсов") + '</strong><span>' + (currentLocale === "zh-CN" ? "仅调整桌面偏好，不控制内核调度。" : "Локальная настройка оболочки, не планировщик ядра") + '</span>' +
        '<div class="profile-options">' + profileButton("saver", currentLocale === "zh-CN" ? "节能" : "Экономия") + profileButton("balanced", currentLocale === "zh-CN" ? "均衡" : "Баланс") + profileButton("performance", currentLocale === "zh-CN" ? "性能" : "Производительность") + '</div></div>' +
        '<div class="permission-row"><div class="permission-copy"><strong>' + (currentLocale === "zh-CN" ? "专注模式" : "Режим фокуса") + '</strong><span>' + (currentLocale === "zh-CN" ? "弱化次要界面元素" : "Приглушить второстепенные элементы оболочки") + '</span></div><button class="permission-toggle" data-setting="focusMode" aria-pressed="' + String(preferences.focusMode) + '">' + (preferences.focusMode ? (currentLocale === "zh-CN" ? "已开启" : "Включено") : (currentLocale === "zh-CN" ? "已关闭" : "Выключено")) + '</button></div>' +
        '<div class="permission-row"><div class="permission-copy"><strong>' + (currentLocale === "zh-CN" ? "减少动态效果" : "Снижение движения") + '</strong><span>' + (currentLocale === "zh-CN" ? "减少装饰性过渡和移动" : "Убрать декоративные переходы и перемещения") + '</span></div><button class="permission-toggle" data-setting="reducedMotion" aria-pressed="' + String(preferences.appearance.reducedMotion) + '">' + (preferences.appearance.reducedMotion ? (currentLocale === "zh-CN" ? "已开启" : "Включено") : (currentLocale === "zh-CN" ? "已关闭" : "Выключено")) + '</button></div>' +
        '<div class="permission-row"><div class="permission-copy"><strong>' + (currentLocale === "zh-CN" ? "降低透明度" : "Снижение прозрачности") + '</strong><span>' + (currentLocale === "zh-CN" ? "使用更致密的表面并关闭背景模糊" : "Плотные поверхности без фонового размытия") + '</span></div><button class="permission-toggle" data-setting="reducedTransparency" aria-pressed="' + String(preferences.appearance.reducedTransparency) + '">' + (preferences.appearance.reducedTransparency ? (currentLocale === "zh-CN" ? "已开启" : "Включено") : (currentLocale === "zh-CN" ? "已关闭" : "Выключено")) + '</button></div>' +
        shellControlPanelMarkup() +
        '<div class="system-notice"><span class="notice-dot"></span><span>' + (currentLocale === "zh-CN" ? "自适应布局和无障碍偏好在桌面外壳中生效。硬件配置、VRR 与 NPU 调度仍需原生系统服务。" : "Адаптивная сетка и настройки доступности работают в оболочке. Аппаратные профили, VRR и NPU-планирование требуют native services.") + '</span></div>' +
        '<p class="window-copy">' + (currentLocale === "zh-CN" ? "设置保存在当前浏览器配置中。" : "Настройки хранятся локально в профиле браузера и могут быть сброшены очисткой данных сайта.") + '</p>';
    case "red-sparrow":
      return redSparrowPanelMarkup();
    case "html-library":
      return '<p class="window-kicker">MORA · ВСТРОЕННЫЕ ПРИЛОЖЕНИЯ</p>' +
        '<h2 class="window-heading">Все HTML-экраны DAK — внутри рабочего стола</h2>' +
        embeddedPageMarkup("desktop-preview", true) +
        '<p class="window-copy">Выберите рабочее приложение, страницу или концепт. Внешние ссылки остаются внешними; неизвестные адреса не принимаются.</p>';
    case "newsroom":
      return embeddedPageMarkup("newsroom-page");
    case "hardware-suite":
      return embeddedPageMarkup("hardware-suite");
    case "mobile-companion":
      return embeddedPageMarkup("mobile-companion");
    case "continuity":
      return continuityPanelMarkup();
    case "provenance":
      return '<p class="window-kicker">PROOF · FILE ORIGIN</p><h2 class="window-heading">Проверка файла</h2>' +
        '<p class="window-copy">SHA-256 вычисляется локально в браузере. Это помогает сравнить контрольные суммы, но не подтверждает автора или подлинность содержимого.</p>' +
        '<label class="file-picker">Выбрать файл для проверки<input type="file" data-provenance-file></label>' +
        '<div class="inspection-report" data-provenance-report>Файл ещё не выбран.</div>' +
        '<div class="system-notice warning"><span class="notice-dot"></span><span>Проверка подписей и C2PA provenance manifest пока не реализована. Не считайте хеш криптографическим подтверждением происхождения.</span></div>';
    case "moi":
      return '<p class="window-kicker">MOI · AI VIRTUAL FITTING</p>' +
        '<h2 class="window-heading">Moi · виртуальная примерочная</h2>' +
        '<p class="window-copy">Ручной режим и каталог одежды работают независимо от AI. Для распознавания позы, сегментации и генеративной примерки можно включить отдельный локальный runtime; браузерная оболочка сама процессы не запускает.</p>' +
        '<div class="moi-workbench-frame"><iframe src="../../projects/vertical-wardrobe/index.html" title="Moi — виртуальная примерочная" loading="lazy" referrerpolicy="no-referrer"></iframe></div>' +
        '<div class="system-notice warning"><span class="notice-dot"></span><span>AI-провайдер экспериментальный. Проверь лицензии и запусти только локальный сервис на 127.0.0.1; модельные веса не входят в DAK.</span></div>';
    case "reaper-workbench":
      return federatedProjectPanel("reaper");
    case "pytyliki-workbench":
      return federatedProjectPanel("pytyliki");
    case "oplague-workbench":
      return federatedProjectPanel("oplague");
    case "ventusample-workbench":
      return federatedProjectPanel("ventusample");
    case "kaskad-k3-workbench":
      return '<p class="window-kicker">KASKAD K3 · PYTYLIKI C11</p>' +
        '<h2 class="window-heading">Точная арифметика в системе счисления 1000</h2>' +
        '<p class="window-copy">Строгий канонический разбор, кодирование, сложение, вычитание и умножение. Нативная реализация работает в пределах signed int64 и явно сообщает о переполнении.</p>' +
        '<div class="setting-block"><strong>Команды</strong><span><code>pytyliki-k3 parse 50k0k</code><br><code>pytyliki-k3 add 999k999 1</code><br><code>pytyliki-k3 mul 50k0k 25</code></span></div>' +
        '<div class="system-notice"><span class="notice-dot"></span><span>Интерактивный вычислитель доступен в нативной Qt-оболочке Mora. Браузерная оболочка остаётся информационной и не запускает внешние процессы.</span></div>' +
        '<p class="window-copy">Область точности: signed int64. Произвольная точность, K3-PAD, K3-RAW и доказательство теорем не заявляются.</p>' +
        '<div class="approval-actions"><a class="action-button" href="../projects/pytyliki/docs/KASKAD_K3_BOUNDED_NATIVE_V1.md" target="_blank" rel="noopener">Спецификация K3</a></div>';
    default:
      return '<h2 class="window-heading">Приложение не найдено</h2>';
  }
}

function redSparrowPanelMarkup() {
  if (isChinese()) {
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
    status.textContent = isChinese()
      ? "本地存储不可用，请先复制重要内容。"
      : "Локальное хранилище недоступно; скопируйте важный текст перед закрытием.";
  }
}

function updateClock() {
  const now = new Date();
  const locale = currentLocale || "ru-RU";
  const time = new Intl.DateTimeFormat(locale, { hour: "2-digit", minute: "2-digit" }).format(now);
  const date = new Intl.DateTimeFormat(locale, { weekday: "long", day: "numeric", month: "long", year: "numeric" }).format(now);
  document.getElementById("hero-clock").textContent = time;
  document.getElementById("status-time").textContent = time;
  document.getElementById("hero-date").textContent = isChinese() ? date : date.charAt(0).toLocaleUpperCase(locale) + date.slice(1);
}

function showToast(message) {
  toastElement.textContent = message;
  toastElement.classList.add("visible");
  window.clearTimeout(toastTimeout);
  toastTimeout = window.setTimeout(() => toastElement.classList.remove("visible"), 2200);
}

function updateActiveApp() {
  const windows = Array.from(windowLayer.querySelectorAll(".app-window"))
    .filter((item) => !item.classList.contains("is-closing"));
  if (windows.length === 0) {
    activeAppLabel.textContent = getMoraMessage("desktop");
  } else {
    windows.sort((a, b) => Number(b.style.zIndex) - Number(a.style.zIndex));
    const topWindow = windows[0];
    activeAppLabel.textContent = appDefinitions[topWindow.dataset.window].name;
  }
  document.querySelectorAll(".dock-item").forEach((item) => {
    item.classList.toggle("is-running", Boolean(windowLayer.querySelector('[data-window="' + item.getAttribute("data-app") + '"]')));
  });
  const runningCount = document.getElementById("blade-running-count");
  if (runningCount) runningCount.textContent = String(windows.length);
  updateBladeRunningIndicators();
}

function focusWindow(appWindow) {
  windowLayer.querySelectorAll(".app-window.is-focused").forEach((item) => {
    item.classList.remove("is-focused");
  });
  appWindow.classList.add("is-focused");
  appWindow.style.zIndex = String(++nextZIndex);
  updateActiveApp();
}

function restoreTopRemainingWindow() {
  const remaining = Array.from(windowLayer.querySelectorAll(".app-window"))
    .filter((item) => !item.classList.contains("is-closing"));
  remaining.sort((a, b) => Number(b.style.zIndex) - Number(a.style.zIndex));
  if (remaining[0]) focusWindow(remaining[0]);
  else updateActiveApp();
}

function openApp(appId) {
  if (!Object.prototype.hasOwnProperty.call(appDefinitions, appId)) return;
  const definition = appDefinitions[appId];
  if (!definition) return;
  let appWindow = windowLayer.querySelector('[data-window="' + appId + '"]');
  if (appWindow) {
    if (appWindow.classList.contains("is-closing")) {
      appWindow.classList.remove("is-closing");
      appWindow.classList.add("is-reopening");
      const reopenEnd = (event) => {
        if (event.target === appWindow && event.animationName === "duck-window-in") {
          appWindow.classList.remove("is-reopening");
          appWindow.removeEventListener("animationend", reopenEnd);
        }
      };
      appWindow.addEventListener("animationend", reopenEnd);
    }
    appWindow.removeAttribute("aria-hidden");
    focusWindow(appWindow);
    return;
  }

  const launchTarget = document.activeElement;
  appWindow = document.createElement("section");
  appWindow._launchTarget = launchTarget;
  appWindow.className = definition.embedded ? "app-window app-window-embedded" : "app-window";
  appWindow.dataset.window = appId;
  appWindow.setAttribute("role", "dialog");
  appWindow.setAttribute("aria-modal", "false");
  appWindow.setAttribute("aria-label", definition.name);
  appWindow.style.setProperty("--accent", definition.color);
  appWindow.style.zIndex = String(++nextZIndex);
  appWindow.innerHTML =
    '<header class="window-titlebar" tabindex="0" aria-label="Панель окна. Стрелки перемещают окно; Shift ускоряет шаг.">' + appIconMarkup(definition.icon, "window-app-icon") + '<span class="window-title">' + definition.name + '</span><button class="window-close" data-action="close" aria-label="Закрыть окно">×</button></header>' +
    '<div class="window-body">' + panelMarkup(appId) + '</div>';
  windowLayer.appendChild(appWindow);
  renderExtensionEntries(appWindow);
  initializeMoraV3Panel(appWindow, appId);
  initializeDuckSystemPanel(appWindow, appId);
  if (BASE_APP_DEFINITIONS[appId]) initializeBaseAppPanel(appWindow);
  if (appId === "mora-commons") initializeCommonsPanel(appWindow);
  if (definition.embedded) initializeEmbeddedPagePanel(appWindow);
  if (appId === "red-sparrow") initRedSparrowPanel(appWindow);
  if (appId === "continuity") initializeContinuityPanel(appWindow);
  if (appId === "settings") {
    initializeSettingsCenter(appWindow, {
      getApplied: () => ({
        powerProfile: preferences.powerProfile,
        focusMode: preferences.focusMode,
        reducedMotion: preferences.appearance.reducedMotion,
        reducedTransparency: preferences.appearance.reducedTransparency,
        density: preferences.appearance.density,
        locale: currentLocale,
        "permission:camera": preferences.permissions.camera,
        "permission:microphone": preferences.permissions.microphone,
        "permission:location": preferences.permissions.location,
        "permission:files": preferences.permissions.files,
        "permission:network": preferences.permissions.network,
        "permission:clipboard": preferences.permissions.clipboard
      }),
      onApply: async (changes) => {
        if (["saver", "balanced", "performance"].includes(changes.powerProfile)) {
          preferences.powerProfile = changes.powerProfile;
        }
        if (changes.focusMode !== undefined) preferences.focusMode = changes.focusMode === true;
        if (changes.reducedMotion !== undefined) preferences.appearance.reducedMotion = changes.reducedMotion === true;
        if (changes.reducedTransparency !== undefined) preferences.appearance.reducedTransparency = changes.reducedTransparency === true;
        if (["comfortable", "compact"].includes(changes.density)) preferences.appearance.density = changes.density;
        for (const capability of ["camera", "microphone", "location", "files", "network", "clipboard"]) {
          const key = "permission:" + capability;
          if (changes[key] !== undefined) preferences.permissions[capability] = changes[key] === true;
        }
        persistPreferences();
        updateSecurityPanel();
        updateWorkspacePanel();
        if (changes.locale !== undefined && changes.locale !== currentLocale) {
          const changed = await setLocale(changes.locale);
          if (!changed) throw new Error("Не удалось применить язык интерфейса.");
        }
      }
    });
  }

  const left = Math.max(16, Math.round((window.innerWidth - appWindow.offsetWidth) / 2));
  const top = Math.max(16, Math.round((window.innerHeight - appWindow.offsetHeight) / 2) - 14);
  appWindow.style.left = left + "px";
  appWindow.style.top = top + "px";
  appWindow.style.transform = "none";
  focusWindow(appWindow);
  appWindow.querySelector(".window-close").focus();
  showToast(definition.name + " открыто");
}

windowLayer.addEventListener("mora-v3-open-app", (event) => {
  const appId = event.detail && event.detail.appId;
  if (typeof appId === "string" && Object.prototype.hasOwnProperty.call(appDefinitions, appId)) {
    openApp(appId);
  }
});

function initializeConcreteThumpPanel(owner) {
  sampleSession(owner);
  renderConcreteThumpSamples(owner);
  refreshConcreteThumpPrompt(owner);
}

function sampleSession(owner) {
  let samples = concreteThumpSessions.get(owner);
  if (!samples) {
    samples = loadConcreteThumpProfile().samples.map((sample) => ({
      ...sample,
      file: null,
      url: null
    }));
    concreteThumpSessions.set(owner, samples);
  }
  return samples;
}

function renderConcreteThumpSamples(owner) {
  const list = owner.querySelector("[data-choir-sample-list]");
  if (!list) return;
  const samples = sampleSession(owner);
  list.replaceChildren();
  const sourceSelect = owner.querySelector("[data-choir-playback-source]");
  if (sourceSelect) {
    const selected = sourceSelect.value;
    sourceSelect.replaceChildren();
    const empty = document.createElement("option");
    empty.value = "";
    empty.textContent = "Нет сэмпла";
    sourceSelect.append(empty);
    samples.forEach((sample, index) => {
      const option = document.createElement("option");
      option.value = String(index);
      option.textContent = sample.name;
      sourceSelect.append(option);
    });
    if (samples.some((sample, index) => String(index) === selected)) sourceSelect.value = selected;
    else if (samples.length) sourceSelect.value = "0";
  }

  if (!samples.length) {
    const empty = document.createElement("li");
    empty.className = "concrete-sample-empty";
    empty.textContent = "Сэмплы ещё не добавлены.";
    list.append(empty);
    return;
  }

  samples.forEach((sample, index) => {
    const item = document.createElement("li");
    item.className = "concrete-sample-card";
    item.dataset.sampleIndex = String(index);

    const heading = document.createElement("strong");
    heading.textContent = sample.name;
    const details = document.createElement("span");
    details.className = "concrete-sample-meta";
    details.textContent = (sample.type || "audio") + " · " +
      Number(sample.size || 0).toLocaleString("ru-RU") + " байт";
    item.append(heading, details);

    if (sample.url) {
      const player = document.createElement("audio");
      player.controls = true;
      player.preload = "metadata";
      player.src = sample.url;
      player.setAttribute("aria-label", "Предпрослушать " + sample.name);
      item.append(player);
    } else {
      const note = document.createElement("span");
      note.className = "concrete-sample-meta";
      note.textContent = "Метаданные сохранены. Для предпрослушивания выберите файл повторно.";
      item.append(note);
    }

    const creditLabel = document.createElement("label");
    creditLabel.textContent = "Источник / автор";
    const credit = document.createElement("input");
    credit.type = "text";
    credit.maxLength = 200;
    credit.placeholder = "Источник, автор или ссылка на лицензию";
    credit.value = sample.credit || "";
    credit.dataset.sampleCredit = "";
    creditLabel.append(credit);

    const rightsLabel = document.createElement("label");
    rightsLabel.textContent = "Основание использования";
    const rights = document.createElement("select");
    rights.dataset.sampleRights = "";
    [
      ["unspecified", "Не указано"],
      ["user-owned", "Моя запись"],
      ["public-domain", "Общественное достояние"],
      ["licensed", "Лицензия"],
      ["permission-granted", "Есть разрешение"]
    ].forEach(([value, label]) => {
      const option = document.createElement("option");
      option.value = value;
      option.textContent = label;
      rights.append(option);
    });
    rights.value = sample.rights || "unspecified";
    rightsLabel.append(rights);
    item.append(creditLabel, rightsLabel);
    list.append(item);
  });
}

function collectConcreteThumpProfile(owner) {
  const base = loadConcreteThumpProfile();
  const samples = sampleSession(owner).map((sample, index) => {
    const item = owner.querySelector('[data-sample-index="' + index + '"]');
    return {
      name: sample.name,
      type: sample.type || "",
      size: Number(sample.size || 0),
      credit: item ? item.querySelector("[data-sample-credit]").value : (sample.credit || ""),
      rights: item ? item.querySelector("[data-sample-rights]").value : (sample.rights || "unspecified")
    };
  });
  return normalizeConcreteThumpProfile({
    ...base,
    bpm: Number(owner.querySelector('[data-beat-range="bpm"]').value),
    swing: Number(owner.querySelector('[data-beat-range="swing"]').value),
    vocalTradition: owner.querySelector('[data-ritual-control="tradition"]').value,
    sampleTreatment: owner.querySelector('[data-ritual-control="treatment"]').value,
    chantSources: Array.from(owner.querySelectorAll("[data-chant-source]:checked"), (input) => input.value),
    samples,
    sequence: Object.fromEntries(Array.from(owner.querySelectorAll("[data-sequence-track]"), (row) => [
      row.dataset.sequenceTrack,
      Array.from(row.querySelectorAll("[data-sequence-step]"), (button) =>
        button.getAttribute("aria-pressed") === "true"
      )
    ]))
  });
}

function selectedConcreteThumpFile(owner) {
  const picker = owner.querySelector("[data-choir-playback-source]");
  if (!picker || picker.value === "") return null;
  const sample = sampleSession(owner)[Number(picker.value)];
  return sample && sample.file ? sample.file : null;
}

function refreshConcreteThumpPrompt(owner) {
  if (!owner) return;
  const output = owner.querySelector("[data-concrete-prompt]");
  if (!output) return;
  output.value = buildConcreteThumpPrompt(collectConcreteThumpProfile(owner));
}

function releaseConcreteThumpSamples(owner) {
  const samples = concreteThumpSessions.get(owner) || [];
  samples.forEach((sample) => {
    if (sample.url) URL.revokeObjectURL(sample.url);
  });
  concreteThumpSessions.delete(owner);
}

function downloadConcreteThumpFile(fileName, source, mimeType) {
  const blob = new Blob([source], { type: mimeType });
  const url = URL.createObjectURL(blob);
  const link = document.createElement("a");
  link.href = url;
  link.download = fileName;
  link.hidden = true;
  document.body.append(link);
  link.click();
  link.remove();
  window.setTimeout(() => URL.revokeObjectURL(url), 1000);
}

function restoreWindowFocus(closingWindow) {
  const remaining = Array.from(windowLayer.querySelectorAll(".app-window"))
    .filter((item) => item !== closingWindow && !item.classList.contains("is-closing"))
    .sort((a, b) => Number(b.style.zIndex) - Number(a.style.zIndex));
  const nextWindow = remaining[0];
  const target = nextWindow
    ? (nextWindow._lastFocusedElement?.isConnected
        ? nextWindow._lastFocusedElement
        : nextWindow.querySelector(".window-close, .window-titlebar"))
    : closingWindow._launchTarget;
  if (target?.isConnected && typeof target.focus === "function") {
    target.focus({ preventScroll: true });
  }
}

function closeWindow(appWindow) {
  if (!appWindow || appWindow.classList.contains("is-closing")) return;
  appWindow.setAttribute("aria-hidden", "true");
  restoreWindowFocus(appWindow);
  if (prefersReducedMotion()) {
    disposeDuckSystemPanel(appWindow);
    disposeMoraV3Panel(appWindow);
    appWindow.remove();
    restoreTopRemainingWindow();
    return;
  }
  appWindow.classList.add("is-closing");
  const finishClose = (event) => {
    if (event.target !== appWindow || event.animationName !== "duck-window-out") return;
    appWindow.removeEventListener("animationend", finishClose);
    appWindow.removeEventListener("animationcancel", cancelClose);
    disposeDuckSystemPanel(appWindow);
    disposeMoraV3Panel(appWindow);
    appWindow.remove();
    restoreTopRemainingWindow();
  };
  const cancelClose = () => appWindow.removeEventListener("animationend", finishClose);
  appWindow.addEventListener("animationend", finishClose);
  appWindow.addEventListener("animationcancel", cancelClose, { once: true });
  updateActiveApp();
}

function closeTopWindow() {
  const windows = Array.from(windowLayer.querySelectorAll(".app-window"));
  if (!windows.length) return;
  windows.sort((a, b) => Number(b.style.zIndex) - Number(a.style.zIndex));
  closeWindow(windows[0]);
}


function getBladeAppIds() {
  if (bladeState.channel === "favorites") {
    return Object.keys(appDefinitions).filter((appId) => bladeState.favorites.has(appId));
  }
  const channel = BLADE_CHANNELS[bladeState.channel];
  if (!channel) return Object.keys(appDefinitions);
  return channel.appIds
    ? channel.appIds.filter((appId) => Object.prototype.hasOwnProperty.call(appDefinitions, appId))
    : Object.keys(appDefinitions);
}

function updateBladeRunningIndicators() {
  if (!bladeStrip) return;
  bladeStrip.querySelectorAll("[data-blade-app]").forEach((card) => {
    const appId = card.dataset.bladeApp;
    const running = Boolean(windowLayer.querySelector('[data-window="' + appId + '"]'));
    card.classList.toggle("is-running", running);
    const stateLabel = card.querySelector(".blade-card-state");
    if (stateLabel) {
      stateLabel.textContent = running ? "ОТКРЫТО" : (bladeState.favorites.has(appId) ? "ИЗБРАННОЕ" : "ПРИЛОЖЕНИЕ");
      stateLabel.classList.toggle("is-running", running);
    }
  });
}

function selectBladeCard(index, focusCard = false, scrollCard = false) {
  const cards = bladeStrip.querySelectorAll("[data-blade-app]");
  if (!cards.length) {
    bladeState.index = 0;
    bladeCounter.textContent = "00 / 00";
    return;
  }

  bladeState.index = (index + cards.length) % cards.length;
  const selectedCard = cards[bladeState.index];

  cards.forEach((card, cardIndex) => {
    const selected = cardIndex === bladeState.index;
    card.classList.toggle("is-selected", selected);
    card.setAttribute("aria-pressed", String(selected));
  });

  const appId = selectedCard.dataset.bladeApp;
  const definition = appDefinitions[appId];
  bladeCounter.textContent =
    String(bladeState.index + 1).padStart(2, "0") + " / " +
    String(cards.length).padStart(2, "0");
  bladeStatus.textContent = definition.name + " · " + definition.subtitle;

  if (scrollCard) {
    const reduceMotion = document.documentElement.classList.contains("reduce-motion") ||
      window.matchMedia("(prefers-reduced-motion: reduce)").matches;
    selectedCard.scrollIntoView({
      behavior: reduceMotion ? "auto" : "smooth",
      inline: "center",
      block: "nearest"
    });
  }
  if (focusCard) selectedCard.focus({ preventScroll: true });
}

function renderBladeStrip(options = {}) {
  bladeState.apps = getBladeAppIds();
  bladeStrip.replaceChildren();

  bladeState.apps.forEach((appId, index) => {
    const definition = appDefinitions[appId];
    const card = document.createElement("button");
    card.type = "button";
    card.className = "blade-card";
    card.dataset.bladeApp = appId;
    card.dataset.bladeIndex = String(index);
    card.dataset.app = appId;
    card.setAttribute("aria-pressed", "false");
    card.setAttribute("aria-label", definition.name + ". " + definition.subtitle);

    const top = document.createElement("span");
    top.className = "blade-card-top";

    const glyph = document.createElement("span");
    glyph.className = "blade-card-glyph";
    glyph.setAttribute("aria-hidden", "true");
    glyph.innerHTML = appIconSvgMarkup(definition.icon);

    const stateLabel = document.createElement("span");
    stateLabel.className = "blade-card-state";
    stateLabel.textContent = bladeState.favorites.has(appId) ? "ИЗБРАННОЕ" : "ПРИЛОЖЕНИЕ";
    top.append(glyph, stateLabel);

    const copy = document.createElement("span");
    copy.className = "blade-card-copy";
    const title = document.createElement("strong");
    title.textContent = definition.name;
    const subtitle = document.createElement("span");
    subtitle.textContent = definition.subtitle;
    copy.append(title, subtitle);

    const bottom = document.createElement("span");
    bottom.className = "blade-card-bottom";
    const marker = document.createElement("span");
    marker.className = "blade-card-index";
    marker.textContent = String(index + 1).padStart(2, "0");
    const indicator = document.createElement("span");
    indicator.className = "blade-card-index";
    indicator.textContent = "DUCK";
    bottom.append(marker, indicator);

    card.append(top, copy, bottom);
    bladeStrip.appendChild(card);
  });

  if (!bladeState.apps.length) {
    const empty = document.createElement("div");
    empty.className = "blade-empty";
    empty.textContent = "Избранных приложений пока нет. Перейдите в раздел «Все» и нажмите X, чтобы сохранить приложение здесь.";
    bladeStrip.appendChild(empty);
    bladeCounter.textContent = "00 / 00";
    bladeStatus.textContent = "Список избранного пуст";
    return;
  }

  bladeState.index = Math.min(bladeState.index, bladeState.apps.length - 1);
  selectBladeCard(bladeState.index, options.focus === true, options.scroll === true);
  updateBladeRunningIndicators();
}

function saveBladeFavorites() {
  try {
    localStorage.setItem(BLADE_FAVORITES_KEY, JSON.stringify(Array.from(bladeState.favorites)));
    return true;
  } catch {
    return false;
  }
}

function toggleBladeFavorite(appId) {
  if (!Object.prototype.hasOwnProperty.call(appDefinitions, appId)) return false;

  const wasFavorite = bladeState.favorites.has(appId);
  if (wasFavorite) bladeState.favorites.delete(appId);
  else bladeState.favorites.add(appId);

  if (!saveBladeFavorites()) {
    if (wasFavorite) bladeState.favorites.add(appId);
    else bladeState.favorites.delete(appId);
    showToast("Не удалось сохранить избранное: локальное хранилище недоступно");
    return false;
  }

  showToast(wasFavorite ? "Убрано из избранного" : "Добавлено в избранное");
  if (bladeState.channel === "favorites") {
    renderBladeStrip();
  } else {
    updateBladeRunningIndicators();
  }

  if (bladeDetails.open && bladeDetails.dataset.app === appId) {
    updateBladeDetailsFavorite();
  }
  return true;
}

function updateBladeDetailsFavorite() {
  const favoriteButton = bladeDetails.querySelector("[data-blade-favorite]");
  const appId = bladeDetails.dataset.app;
  if (!favoriteButton || !appId) return;
  favoriteButton.textContent = bladeState.favorites.has(appId) ? "Убрать из избранного" : "В избранное";
}

function openBladeDetails() {
  const appId = bladeState.apps[bladeState.index];
  const definition = appDefinitions[appId];
  if (!definition) return;

  bladeDetails.dataset.app = appId;
  bladeDetails.querySelector("#blade-details-title").textContent = definition.name;
  bladeDetails.querySelector("#blade-details-subtitle").textContent = definition.subtitle;

  const categories = Object.entries(BLADE_CHANNELS)
    .filter(([key, channel]) => key !== "all" && key !== "favorites" && channel.appIds.includes(appId))
    .map(([, channel]) => channel.label);
  bladeDetails.querySelector("#blade-details-category").textContent = categories.length
    ? categories.join(" · ")
    : "Все приложения";

  const isRunning = Boolean(windowLayer.querySelector('[data-window="' + appId + '"]'));
  bladeDetails.querySelector("#blade-details-state").textContent = isRunning ? "Открыто" : "Закрыто";
  const openButton = bladeDetails.querySelector("#blade-details-open");
  openButton.dataset.app = appId;
  updateBladeDetailsFavorite();

  if (typeof bladeDetails.showModal === "function") bladeDetails.showModal();
  else bladeDetails.setAttribute("open", "");
}

function closeBladeDetails() {
  if (bladeDetails.open && typeof bladeDetails.close === "function") bladeDetails.close();
  else bladeDetails.removeAttribute("open");
}

function setBladeChannel(channelName) {
  if (!Object.prototype.hasOwnProperty.call(BLADE_CHANNELS, channelName)) return;
  bladeState.channel = channelName;
  bladeState.index = 0;
  bladeLauncher.querySelectorAll("[data-launch-channel]").forEach((button) => {
    const active = button.dataset.launchChannel === channelName;
    button.classList.toggle("is-active", active);
    button.setAttribute("aria-pressed", String(active));
  });
  renderBladeStrip({ scroll: true });
}

function initializeBladeLauncher() {
  bladeLauncher.addEventListener("click", (event) => {
    const channelButton = event.target.closest("[data-launch-channel]");
    if (channelButton) {
      setBladeChannel(channelButton.dataset.launchChannel);
      return;
    }

    const card = event.target.closest("[data-blade-index]");
    if (card) {
      selectBladeCard(Number(card.dataset.bladeIndex));
      return;
    }

    const actionButton = event.target.closest("[data-blade-action]");
    if (!actionButton) return;

    const appId = bladeState.apps[bladeState.index];
    if (!appId) return;

    if (actionButton.dataset.bladeAction === "open") openApp(appId);
    else if (actionButton.dataset.bladeAction === "favorite") toggleBladeFavorite(appId);
    else if (actionButton.dataset.bladeAction === "details") openBladeDetails();
  });

  bladeDetails.addEventListener("click", (event) => {
    if (event.target === bladeDetails || event.target.closest("[data-blade-close]")) {
      closeBladeDetails();
      return;
    }

    const favoriteButton = event.target.closest("[data-blade-favorite]");
    if (favoriteButton) {
      toggleBladeFavorite(bladeDetails.dataset.app);
      return;
    }

    if (event.target.closest("#blade-details-open")) closeBladeDetails();
  });

  document.addEventListener("keydown", (event) => {
    if (!bladeLauncher.contains(document.activeElement) || bladeDetails.open ||
        event.altKey || event.ctrlKey || event.metaKey) return;
    if (event.target.closest("input, textarea, select, [contenteditable='true']")) return;

    if (event.key === "ArrowRight") {
      event.preventDefault();
      selectBladeCard(bladeState.index + 1, true, true);
    } else if (event.key === "ArrowLeft") {
      event.preventDefault();
      selectBladeCard(bladeState.index - 1, true, true);
    } else if (event.key === "Home") {
      event.preventDefault();
      selectBladeCard(0, true, true);
    } else if (event.key === "End") {
      event.preventDefault();
      selectBladeCard(bladeState.apps.length - 1, true, true);
    } else if (event.key.toLowerCase() === "a") {
      event.preventDefault();
      const appId = bladeState.apps[bladeState.index];
      if (appId) openApp(appId);
    } else if (event.key.toLowerCase() === "x") {
      event.preventDefault();
      const appId = bladeState.apps[bladeState.index];
      if (appId) toggleBladeFavorite(appId);
    } else if (event.key.toLowerCase() === "y") {
      event.preventDefault();
      openBladeDetails();
    }
  });

  renderBladeStrip();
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
  const klipotCopy = event.target.closest("[data-klipot-copy]");
  if (klipotCopy) {
    const command = klipotCopy.dataset.klipotCopy;
    const status = klipotCopy.closest(".app-window")?.querySelector("[data-klipot-status]");
    const copyFallback = () => {
      const field = document.createElement("textarea");
      field.value = command;
      field.setAttribute("readonly", "");
      field.style.position = "fixed";
      field.style.opacity = "0";
      document.body.appendChild(field);
      field.select();
      const copied = document.execCommand("copy");
      field.remove();
      if (!copied) throw new Error("Clipboard unavailable");
    };
    const copied = navigator.clipboard && navigator.clipboard.writeText
      ? navigator.clipboard.writeText(command).catch(copyFallback)
      : Promise.resolve().then(copyFallback);
    copied.then(() => {
      if (status) status.textContent = "Команда скопирована. Выполните её в терминале на компьютере с установленным Klipot.";
      showToast("Команда Klipot скопирована");
    }).catch(() => {
      if (status) status.textContent = "Не удалось скопировать. Команда: " + command;
      showToast("Скопируйте команду вручную");
    });
    return;
  }

  const saveRedSparrow = event.target.closest('[data-action="save-red-sparrow"]');
  if (saveRedSparrow) {
    const owner = saveRedSparrow.closest(".app-window");
    const input = owner && owner.querySelector("[data-red-sparrow-note]");
    const status = owner && owner.querySelector("[data-red-sparrow-status]");
    const note = input ? input.value.slice(0, 6000) : "";
    writeLocalDocument("red-sparrow.notes", { text: note }).then((result) => {
      if (status) status.textContent = isChinese()
        ? (result.backend === "indexeddb" ? "已保存到本机 IndexedDB。" : "已保存到本机浏览器备用存储。")
        : (result.backend === "indexeddb" ? "Сохранено в локальную IndexedDB." : "Сохранено в локальном резервном хранилище браузера.");
      showToast(isChinese() ? "创作笔记已保存" : "Творческие заметки сохранены");
    }).catch(() => {
      if (status) status.textContent = isChinese() ? "保存失败；请复制文本。" : "Не удалось сохранить; скопируйте текст.";
    });
    return;
  }
  const setupComplete = event.target.closest('[data-action="setup-complete"]');
  if (setupComplete) {
    const status = setupComplete.closest(".app-window").querySelector("[data-setup-status]");
    try {
      localStorage.setItem("dakos.mora.setupup.v1", new Date().toISOString());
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

  const sequenceStep = event.target.closest("[data-sequence-step]");
  if (sequenceStep) {
    const active = sequenceStep.getAttribute("aria-pressed") !== "true";
    sequenceStep.setAttribute("aria-pressed", String(active));
    sequenceStep.classList.toggle("active", active);
    return;
  }

  const beatSave = event.target.closest('[data-action="save-beat-profile"]');
  if (beatSave) {
    const owner = beatSave.closest(".app-window");
    const bpm = Number(owner.querySelector('[data-beat-range="bpm"]').value);
    const swing = Number(owner.querySelector('[data-beat-range="swing"]').value);
    try {
      localStorage.setItem("dakos.mora.concrete-thump.v1", JSON.stringify({ bpm, swing, savedAt: new Date().toISOString() }));
      owner.querySelector("[data-beat-status]").textContent = "Профиль " + bpm + " BPM / " + swing + "% сохранён локально.";
      showToast("Ритмический профиль сохранён");
    } catch {
      owner.querySelector("[data-beat-status]").textContent = "Не удалось сохранить профиль браузера.";
    }
    return;
  }

  const playBeat = event.target.closest('[data-action="play-beat"]');
  if (playBeat) {
    const owner = playBeat.closest(".app-window");
    const profile = collectConcreteThumpProfile(owner);
    const stopButton = owner.querySelector('[data-action="stop-beat"]');
    const status = owner.querySelector("[data-beat-status]");
    playBeat.disabled = true;
    stopButton.disabled = false;
    status.textContent = "Готовлю четырёхтактовый рисунок…";
    playConcreteThump({ owner, profile, sampleFile: selectedConcreteThumpFile(owner) })
      .then(({ durationSeconds, choirLoaded }) => {
        status.textContent = choirLoaded
          ? "Играют drums, 808 и выбранные хоровые chops · " + durationSeconds.toFixed(1) + " с."
          : "Играют drums и 808. Импортируйте и выберите аудиофайл для хоровой дорожки.";
        globalThis.setTimeout(() => {
          if (!owner.isConnected) return;
          playBeat.disabled = false;
          stopButton.disabled = true;
        }, durationSeconds * 1000 + 350);
      })
      .catch((error) => {
        playBeat.disabled = false;
        stopButton.disabled = true;
        status.textContent = error.message || "Не удалось запустить предпрослушивание.";
      });
    return;
  }

  const stopBeat = event.target.closest('[data-action="stop-beat"]');
  if (stopBeat) {
    const owner = stopBeat.closest(".app-window");
    stopConcreteThump(owner);
    const playButton = owner.querySelector('[data-action="play-beat"]');
    playButton.disabled = false;
    stopBeat.disabled = true;
    owner.querySelector("[data-beat-status]").textContent = "Предпрослушивание остановлено.";
    return;
  }

  const wavExport = event.target.closest('[data-action="export-beat-wav"]');
  if (wavExport) {
    const owner = wavExport.closest(".app-window");
    const profile = collectConcreteThumpProfile(owner);
    const status = owner.querySelector("[data-beat-status]");
    wavExport.disabled = true;
    status.textContent = "Рендерю четырёхтактовый WAV локально…";
    renderConcreteThumpWav({ profile, sampleFile: selectedConcreteThumpFile(owner) })
      .then((blob) => {
        downloadConcreteThumpFile("concrete-thump-" + profile.bpm + "bpm.wav", blob, "audio/wav");
        status.textContent = "WAV создан локально. Проверьте результат перед использованием в другом аудиоредакторе.";
      })
      .catch((error) => {
        status.textContent = error.message || "Не удалось выполнить WAV-рендер.";
      })
      .finally(() => {
        wavExport.disabled = false;
      });
    return;
  }

  const beatExport = event.target.closest('[data-action="export-beat-profile"]');
  if (beatExport) {
    const owner = beatExport.closest(".app-window");
    const profile = collectConcreteThumpProfile(owner);
    const bundle = {
      schema: "duckos.concrete-thump-export.v1",
      exportedAt: new Date().toISOString(),
      profile,
      audioFilesIncluded: false,
      notice: "Export contains settings and sample metadata only; audio bytes are not embedded."
    };
    downloadConcreteThumpFile("duckos-concrete-thump-profile.json", JSON.stringify(bundle, null, 2), "application/json");
    owner.querySelector("[data-beat-status]").textContent = "JSON-профиль экспортирован. Аудиофайлы в пакет не включены.";
    return;
  }

  const promptExport = event.target.closest('[data-action="export-prompt"]');
  if (promptExport) {
    const owner = promptExport.closest(".app-window");
    const prompt = buildConcreteThumpPrompt(collectConcreteThumpProfile(owner));
    downloadConcreteThumpFile("east-slavic-ritual-trap-prompt.txt", prompt + "\n", "text/plain;charset=utf-8");
    owner.querySelector("[data-beat-status]").textContent = "Промпт экспортирован (" + prompt.length + " символов).";
    return;
  }

  const reaperExport = event.target.closest('[data-action="export-reaper-grid"]');
  if (reaperExport) {
    const owner = reaperExport.closest(".app-window");
    const profile = collectConcreteThumpProfile(owner);
    const source = createReaperGridSource(profile);
    downloadConcreteThumpFile("duckos-ritual-trap-grid.rpr", source, "text/plain;charset=utf-8");
    owner.querySelector("[data-beat-status]").textContent = "Сетка таймингов Reaper экспортирована как .rpr. Это расчётная программа, не аудиодвижок.";
    return;
  }

  const clearSamples = event.target.closest('[data-action="clear-choir-samples"]');
  if (clearSamples) {
    const owner = clearSamples.closest(".app-window");
    sampleSession(owner).forEach((sample) => {
      if (sample.url) URL.revokeObjectURL(sample.url);
    });
    concreteThumpSessions.set(owner, []);
    saveConcreteThumpProfile(collectConcreteThumpProfile(owner));
    renderConcreteThumpSamples(owner);
    owner.querySelector("[data-beat-status]").textContent = "Список сэмплов очищен.";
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

  const joraComposeButton = event.target.closest('[data-action="jora-compose"]');
  if (joraComposeButton) {
    const owner = joraComposeButton.closest(".app-window");
    if (!owner) return;
    const preview = owner.querySelector("[data-jora-preview]");
    const exportButton = owner.querySelector('[data-action="jora-export"]');
    const components = Array.from(owner.querySelectorAll("[data-jora-component]:checked"))
      .map((item) => item.dataset.joraComponent);
    const locales = Array.from(owner.querySelectorAll("[data-jora-locale]:checked"))
      .map((item) => item.dataset.joraLocale);
    const languageTargets = Array.from(owner.querySelectorAll("[data-jora-target]:checked"))
      .map((item) => item.dataset.joraTarget);
    try {
      const composed = composeJoraRequest({
        components,
        name: owner.querySelector("[data-jora-app-name]").value,
        locales,
        preferredLocale: owner.querySelector("[data-jora-preferred]").value,
        languageTargets,
        nameStyle: owner.querySelector("[data-jora-name-style]").value,
        graphTopology: owner.querySelector("[data-jora-topology]").value,
        graphObjective: owner.querySelector("[data-jora-objective]").value,
        graphVariants: Number(owner.querySelector("[data-jora-variants]").value),
        graphVariation: Number(owner.querySelector("[data-jora-variation]").value),
        graphSeed: owner.querySelector("[data-jora-graph-seed]").value,
      });
      joraDrafts.set(owner, composed.request);
      preview.replaceChildren();
      const name = document.createElement("strong");
      name.className = "jora-preview-name";
      name.textContent = composed.name;
      const formula = document.createElement("p");
      formula.textContent = composed.formula + " = " + composed.name;
      const nameVariants = document.createElement("small");
      nameVariants.textContent = "Другие варианты названия: " + composed.nameSuggestions.join(" · ");
      const detail = document.createElement("small");
      detail.textContent = "Цели: " + composed.languageTargets.join(" + ").toUpperCase() + " · локали: " + composed.generatedLocales.join(", ").toUpperCase();
      const graphSummary = document.createElement("small");
      graphSummary.textContent = "Графы: " + composed.graphPlan.variants + " · топология: " + composed.graphPlan.topologyLabel + " · цель: " + composed.graphPlan.objectiveLabel + " · вариативность: " + composed.graphPlan.variation + "% · seed: " + composed.graphPlan.seed + " · Jora выберет лучший граф по целевой метрике";
      const graphChoices = document.createElement("small");
      graphChoices.textContent = "Доступные структуры: " + composed.graphPlan.availableTopologies.map((item) => item.label).join(" · ");
      const maturity = document.createElement("small");
      maturity.textContent = composed.pendingTargets.length ? "Дополнительные языки ожидают адаптеров; сейчас генерируется Reaper. Функциональные модули остаются спецификациями." : "Следующий шаг: экспортировать запрос и выполнить локальную сборку. Функциональные модули пока спецификации.";
      preview.append(name, formula, nameVariants, detail, graphSummary, graphChoices, maturity);
      exportButton.disabled = false;
      showToast("Приложение подготовлено: " + composed.name);
    } catch (error) {
      joraDrafts.delete(owner);
      exportButton.disabled = true;
      preview.textContent = error.message || "Не удалось сформировать формулу.";
    }
    return;
  }

  const joraExportButton = event.target.closest('[data-action="jora-export"]');
  if (joraExportButton) {
    const owner = joraExportButton.closest(".app-window");
    const request = owner && joraDrafts.get(owner);
    if (!request) {
      showToast("Сначала сформируйте формулу приложения");
      return;
    }
    const payload = JSON.stringify(request, null, 2) + "\n";
    const blob = new Blob([payload], { type: "application/json;charset=utf-8" });
    const objectUrl = URL.createObjectURL(blob);
    const anchor = document.createElement("a");
    anchor.href = objectUrl;
    anchor.download = "jora-request.json";
    document.body.appendChild(anchor);
    anchor.click();
    anchor.remove();
    window.setTimeout(() => URL.revokeObjectURL(objectUrl), 1000);
    showToast("Запрос Jora экспортирован");
    return;
  }

  const opener = event.target.closest("[data-app]");
  if (opener) {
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
    if (owner && owner.dataset.window === "gloverty") {
      const active = Array.from(owner.querySelectorAll('.switch[aria-checked="true"]')).length;
      const status = owner.querySelector("[data-scene-status]");
      status.textContent = active ? "Активных сценариев: " + active + ". Реальные устройства не затрагиваются." : "Все сценарии выключены.";
    }
    if (owner && owner.dataset.window === "unify") {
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
  const joraInput = event.target.closest(
    "[data-jora-app-name], [data-jora-component], [data-jora-locale], [data-jora-target], [data-jora-preferred], [data-jora-name-style], [data-jora-topology], [data-jora-variants], [data-jora-variation], [data-jora-graph-seed], [data-jora-objective]"
  );
  if (joraInput) {
    const owner = joraInput.closest(".app-window");
    if (owner) {
      joraDrafts.delete(owner);
      const exportButton = owner.querySelector('[data-action="jora-export"]');
      const preview = owner.querySelector("[data-jora-preview]");
      if (exportButton) exportButton.disabled = true;
      if (preview) preview.textContent = "Параметры изменены. Сформируйте формулу заново перед экспортом.";
      const variationValue = owner.querySelector("[data-jora-variation-value]");
      const variationInput = owner.querySelector("[data-jora-variation]");
      if (variationValue && variationInput) variationValue.textContent = variationInput.value + "%";
    }
    return;
  }

  const beatRange = event.target.closest("[data-beat-range]");
  if (beatRange) {
    const output = beatRange.closest(".extension-range-row").querySelector('[data-beat-value="' + beatRange.dataset.beatRange + '"]');
    if (output) output.textContent = beatRange.dataset.beatRange === "bpm" ? beatRange.value + " BPM" : beatRange.value + "%";
    refreshConcreteThumpPrompt(beatRange.closest(".app-window"));
    return;
  }
  if (concreteControl) {
    refreshConcreteThumpPrompt(concreteControl.closest(".app-window"));
    return;
  }
  const range = event.target.closest("[data-range]");
  if (!range) return;
  const valueLabel = range.closest(".control-row").querySelector('[data-range-value="' + range.dataset.range + '"]');
  if (valueLabel) valueLabel.textContent = range.value + "%";
});

windowLayer.addEventListener("focusin", (event) => {
  const appWindow = event.target.closest(".app-window");
  if (appWindow && !appWindow.classList.contains("is-closing")) {
    appWindow._lastFocusedElement = event.target;
  }
});

windowLayer.addEventListener("pointerdown", (event) => {
  const appWindow = event.target.closest(".app-window");
  if (!appWindow) return;
  focusWindow(appWindow);
  const header = event.target.closest(".window-titlebar");
  if (header && event.button === 0) startWindowDrag(appWindow, header, event);
});

windowLayer.addEventListener("keydown", (event) => {
  const header = event.target.closest(".window-titlebar");
  if (!header || event.target !== header) return;
  const directions = {
    ArrowLeft: [-1, 0], ArrowRight: [1, 0],
    ArrowUp: [0, -1], ArrowDown: [0, 1]
  };
  const direction = directions[event.key];
  if (!direction) return;
  const appWindow = header.closest(".app-window");
  const step = event.shiftKey ? 48 : 16;
  const width = appWindow.offsetWidth;
  const height = appWindow.offsetHeight;
  const currentLeft = Number.parseFloat(appWindow.style.left) || appWindow.offsetLeft;
  const currentTop = Number.parseFloat(appWindow.style.top) || appWindow.offsetTop;
  const maxLeft = Math.max(8, window.innerWidth - width - 8);
  const maxTop = Math.max(56, window.innerHeight - height - 72);
  appWindow.style.left = Math.min(maxLeft, Math.max(8, currentLeft + direction[0] * step)) + "px";
  appWindow.style.top = Math.min(maxTop, Math.max(56, currentTop + direction[1] * step)) + "px";
  focusWindow(appWindow);
  event.preventDefault();
});

document.addEventListener("keydown", (event) => {
  if (event.key !== "Escape") return;
  if (bladeDetails.open) {
    closeBladeDetails();
    return;
  }
  closeTopWindow();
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
  const shellMode = event.target.closest("[data-shell-mode]");
  if (shellMode) {
    applyShellControlChange({ mode: shellMode.dataset.shellMode }, "Режим MORA: " + shellMode.dataset.shellMode);
    return;
  }

  const shellProfile = event.target.closest("[data-shell-profile]");
  if (shellProfile) {
    applyShellControlChange({ profile: shellProfile.dataset.shellProfile }, "Профиль MORA: " + SHELL_PROFILE_LABELS[shellProfile.dataset.shellProfile]);
    return;
  }

  const shellField = event.target.closest("[data-shell-field]");
  if (shellField) {
    const field = shellField.dataset.shellField;
    const value = shellField.dataset.shellValue;
    if (!SHELL_CONTROL_CHOICES[field]?.some((choice) => choice[0] === value)) return;
    applyShellControlChange({ selections: { [field]: value } }, SHELL_FIELD_LABELS[field] + ": " + value);
    return;
  }

  const shellLock = event.target.closest("[data-shell-lock]");
  if (shellLock) {
    const field = shellLock.dataset.shellLock;
    if (!SHELL_CONTROL_FIELDS.includes(field)) return;
    const locks = new Set(shellControlConfig.locks);
    if (locks.has(field)) locks.delete(field);
    else locks.add(field);
    applyShellControlChange({ locks: [...locks] }, SHELL_FIELD_LABELS[field] + (locks.has(field) ? " закреплено" : " снова адаптируется"));
    return;
  }

  const shellAction = event.target.closest("[data-shell-action]");
  if (shellAction?.dataset.shellAction === "reset") {
    const defaults = createDefaultShellControlConfig();
    const persisted = saveShellControlConfig(defaults);
    shellControlConfig = defaults;
    refreshShellControlEnvironment();
    updateWorkspacePanel();
    showToast(persisted ? "MORA возвращена к автоматическому профилю" : "Автоматический профиль действует до закрытия сессии");
    return;
  }
  if (shellAction?.dataset.shellAction === "import") {
    const input = shellAction.closest(".app-window")?.querySelector("[data-shell-import]");
    input?.click();
    return;
  }
  if (shellAction?.dataset.shellAction === "export") {
    const blob = new Blob([exportShellControlConfig(shellControlConfig)], { type: "application/json;charset=utf-8" });
    const url = URL.createObjectURL(blob);
    const anchor = document.createElement("a");
    anchor.href = url;
    anchor.download = "mora-shell-control.v1.json";
    document.body.appendChild(anchor);
    anchor.click();
    anchor.remove();
    window.setTimeout(() => URL.revokeObjectURL(url), 1000);
    showToast("Профиль MORA экспортирован");
    return;
  }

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

  const density = event.target.closest("[data-density]");
  if (density) {
    const nextDensity = density.dataset.density;
    if (nextDensity !== "comfortable" && nextDensity !== "compact") return;
    preferences.appearance.density = nextDensity;
    persistPreferences();
    applyPreferences();
    updateWorkspacePanel();
    showToast(nextDensity === "compact" ? "Компактная плотность включена" : "Комфортная плотность включена");
    return;
  }

  const themeMode = event.target.closest("[data-theme-mode]");
  if (themeMode) {
    const mode = themeMode.dataset.themeMode;
    if (mode !== "dark" && mode !== "light") return;
    preferences.appearance.theme = mode;
    persistPreferences();
    applyPreferences();
    updateWorkspacePanel();
    showToast(mode === "dark" ? "MORA Dark включена" : "MORA Light включена");
    return;
  }

  const setting = event.target.closest("[data-setting]");
  if (setting) {
    if (setting.dataset.setting === "focusMode") {
      preferences.focusMode = !preferences.focusMode;
    } else if (setting.dataset.setting === "reducedMotion") {
      preferences.appearance.reducedMotion = !preferences.appearance.reducedMotion;
    } else if (setting.dataset.setting === "reducedTransparency") {
      preferences.appearance.reducedTransparency = !preferences.appearance.reducedTransparency;
    } else {
      return;
    }
    persistPreferences();
    applyPreferences();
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
      applyPreferences();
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
  const shellImportInput = event.target.closest("[data-shell-import]");
  if (shellImportInput) {
    const file = shellImportInput.files?.[0];
    shellImportInput.value = "";
    if (!file) return;
    if (file.size > 32 * 1024) {
      showToast("Профиль MORA превышает лимит 32 КБ");
      return;
    }
    try {
      const imported = JSON.parse(await file.text());
      if (imported?.schema !== "mora.shell-control.v1") {
        throw new TypeError("Неизвестная версия профиля MORA");
      }
      const normalized = normalizeShellControlConfig(imported);
      const persisted = saveShellControlConfig(normalized);
      shellControlConfig = normalized;
      refreshShellControlEnvironment();
      updateWorkspacePanel();
      showToast(persisted ? "Профиль MORA импортирован" : "Профиль импортирован только в текущую сессию");
    } catch (error) {
      showToast(error.message || "Не удалось прочитать профиль MORA");
    }
    return;
  }

  const localeSelect = event.target.closest("[data-locale-select]");
  if (localeSelect) { setLocale(localeSelect.value); updateWorkspacePanel(); return; }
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

initializeBladeLauncher();
applyPreferences();
refreshShellControlEnvironment();
window.addEventListener("resize", refreshShellControlEnvironment, { passive: true });
window.addEventListener("orientationchange", refreshShellControlEnvironment, { passive: true });
for (const query of ["(prefers-color-scheme: light)", "(prefers-reduced-motion: reduce)", "(prefers-reduced-transparency: reduce)", "(pointer: coarse)", "(hover: hover)"]) {
  try {
    const media = window.matchMedia(query);
    if (typeof media.addEventListener === "function") media.addEventListener("change", refreshShellControlEnvironment);
  } catch {
    /* Environment signals are optional; automatic mode has safe defaults. */
  }
}
void loadThemeDocument();
updateClock();
window.setInterval(updateClock, 1000);
updateActiveApp();

if ("serviceWorker" in navigator &&
    (location.protocol === "https:" || location.hostname === "localhost" || location.hostname === "127.0.0.1")) {
  window.addEventListener("load", () => {
    navigator.serviceWorker.register("./service-worker.js", { type: "module" }).catch(() => {
      // The desktop remains usable when offline installation is unavailable.
    });
  });
}