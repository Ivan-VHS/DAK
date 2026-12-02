import { personalAppDefinitions, renderPersonalApp, installPersonalSuite } from "./personal-suite.js";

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
import { buildCompatibilityCommand, compatibilityPanelMarkup } from "./compatibility.js";

const DUCK_ACCENT = "#FFD400";

const appDefinitions = {
  cockos: { name: "Cockos", subtitle: "Звук и запись", color: "#BDA27D", glyph: "∿" },
  kavun: { name: "Kavun", subtitle: "Фотографии", color: "#AF806B", glyph: "◒" },
  kabon: { name: "Ka-bon", subtitle: "Финансы", color: "#D58B3D", glyph: "₴" },
  gloverty: { name: "Gloverty", subtitle: "Сценарии", color: "#A78A8A", glyph: "ϟ" },
  po: { name: "Po", subtitle: "Компас", color: "#AAA18A", glyph: "⌖" },
  illidia: { name: "Illidia", subtitle: "Игры", color: "#82916F", glyph: "⌘" },
  unify: { name: "Unify", subtitle: "Устройства", color: "#7C9387", glyph: "∞" },
  "mora-ai": { name: "Mora AI", subtitle: "Намерения и планы", color: "#C19A6A", glyph: "✦" },
  security: { name: "Sentinel", subtitle: "Права и доверие", color: "#829078", glyph: "◇" },
  updates: { name: "Restore", subtitle: "Обновления и откат", color: "#A97866", glyph: "↶" },
  runtime: { name: "Bridge", subtitle: "Windows compatibility", color: "#948F7D", glyph: "⇄" },
  workspace: { name: "Control", subtitle: "Среда и питание", color: "#A08B98", glyph: "⌘" },
  provenance: { name: "Proof", subtitle: "Файлы и SHA-256", color: "#8A8A76", glyph: "⌁" },
  "mora-boost": { name: "Mora Boost", subtitle: "Игровая производительность", color: "#A6A17D", glyph: "⚡" },
  ...personalAppDefinitions
};
const paletteDefinitions = [
  {
    id: "solar",
    name: "Obsidian Solar",
    description: "Чёрный · белый · солнечный жёлтый",
    glyph: "◒",
    page: "#080A0D",
    swatches: ["#080A0D", "#F6F7F8", "#F2C94C", "#AEB8C2"]
  },
  {
    id: "amber",
    name: "Graphite Gold",
    description: "Графит · холодный белый · золотистый жёлтый",
    glyph: "A",
    page: "#101113",
    swatches: ["#101113", "#F5F5F2", "#E7B93E", "#B0B0AA"]
  },
  {
    id: "arctic",
    name: "Ivory Signal",
    description: "Светлая кость · угольный · охристый жёлтый",
    glyph: "❖",
    page: "#F7F7F4",
    swatches: ["#F7F7F4", "#161719", "#8A6500", "#C7C7C0"]
  },
  {
    id: "amethyst",
    name: "Carbon Signal",
    description: "Глубокий чёрный · серебро · лимонный жёлтый",
    glyph: "✦",
    page: "#191919",
    swatches: ["#191919", "#F8F8F8", "#FFD400", "#A7A7A7"]
  },
  {
    id: "jade",
    name: "Slate Signal",
    description: "Сланцевый графит · белый · приглушённый жёлтый",
    glyph: "◈",
    page: "#202326",
    swatches: ["#202326", "#F1F3F4", "#D8AD33", "#9FA4A9"]
  }
];


const webAppIds = new Set(["cockos", "kavun", "kabon", "gloverty", "po", "illidia", "unify"]);
const nativeApps = {
  reaper: {
    appId: "native-reaper",
    name: "Reaper Studio",
    repository: "https://github.com/Ivan-VHS/Reaper",
    description: "Язык Reaper/MOST, Studio IDE, проверка и запуск программ, отладчик и LSP/DAP."
  },
  oplague: {
    appId: "native-oplague",
    name: "OPlague",
    repository: "https://github.com/Ivan-VHS/OPlague",
    description: "Локальная read-only инвентаризация устройств и инспекция INF, ZIP и PE/COFF."
  },
  ventusample: {
    appId: "native-ventusample",
    name: "VentuSample",
    repository: "https://github.com/Ivan-VHS/VentuSample",
    description: "Нативная C++20/Qt 6 рабочая станция для генерации сэмплов и офлайн-DSP."
  },
  pytyliki: {
    appId: "native-pytyliki",
    name: "Pytyliki",
    repository: "https://github.com/Ivan-VHS/Pytyliki",
    description: "Рабочая станция процессорных систем с C11-ядром и Windows GUI."
  }
};
const nativeAvailability = new Map();
let nativeBridgeOnline = false;

const windowLayer = document.getElementById("window-layer");
const activeAppLabel = document.getElementById("active-app");
const toastElement = document.getElementById("toast");
let nextZIndex = 10;
let toastTimeout = null;


let preferences = loadPreferences();
let pendingIntentPlan = null;

function applyPreferences() {
  document.documentElement.classList.toggle("reduce-motion", preferences.appearance.reducedMotion);
  document.documentElement.dataset.theme = "duck";
  document.body.classList.toggle("focus-mode", preferences.focusMode);
  document.documentElement.dataset.powerProfile = preferences.powerProfile;

  const palette = paletteDefinitions.find((item) => item.id === preferences.appearance.theme)
    || paletteDefinitions[0];
  const themeColor = document.querySelector('meta[name="theme-color"]');
  if (themeColor) themeColor.content = palette.page;

  const themeButton = document.querySelector('[data-action="toggle-theme"]');
  if (themeButton) {
    themeButton.textContent = palette.glyph;
    themeButton.setAttribute("aria-label", "Текущая палитра: " + palette.name + ". Нажмите, чтобы переключить.");
    themeButton.title = "Палитра: " + palette.name;
  }
}

function persistPreferences() {
  preferences = normalizePreferences(preferences);
  savePreferences(preferences);
  applyPreferences();
  syncNativeThemePreference();
}

async function syncNativeThemePreference() {
  try {
    const response = await fetch("/api/theme", {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify({ theme: preferences.appearance.theme })
    });
    if (!response.ok) return false;
    return true;
  } catch {
    return false;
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
function paletteChoicesMarkup() {
  return '<div class="palette-options" role="group" aria-label="Выбор цветовой палитры">' +
    paletteDefinitions.map((palette) => {
      const active = preferences.appearance.theme === palette.id;
      const swatches = palette.swatches.map((color) =>
        '<i class="palette-swatch" style="--swatch-color:' + color + '"></i>'
      ).join("");
      return '<button class="palette-choice" type="button" data-palette="' + palette.id +
        '" aria-pressed="' + String(active) + '">' +
        '<span class="palette-choice-copy"><strong>' + palette.name + '</strong>' +
        '<small>' + palette.description + '</small></span>' +
        '<span class="palette-swatches" aria-hidden="true">' + swatches + '</span></button>';
    }).join("") +
    '</div>';
}

function updatePalettePanel(panel = windowLayer.querySelector('[data-window="workspace"]')) {
  if (!panel) return;
  panel.querySelectorAll("[data-palette]").forEach((button) => {
    button.setAttribute("aria-pressed", String(button.dataset.palette === preferences.appearance.theme));
  });
}

function selectPalette(paletteId) {
  if (!paletteDefinitions.some((palette) => palette.id === paletteId)) return;
  preferences.appearance.theme = paletteId;
  persistPreferences();
  updatePalettePanel();
  const palette = paletteDefinitions.find((item) => item.id === paletteId);
  showToast("Палитра: " + palette.name);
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
  const agentWindow = windowLayer.querySelector('[data-window="mora-ai"]');
  if (agentWindow) {
    renderIntentPlan(agentWindow, null);
    agentWindow.querySelector("[data-intent-status]").textContent = "Подтверждённые локальные настройки применены.";
  }
  for (const appId of appsToOpen) openApp(appId);
  showToast("План Mora выполнен");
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
    button.textContent = enabled ? "Включено" : "Выключено";
  });
  updatePalettePanel(panel);
}

function nativeAvailabilityMessage(nativeId) {
  const state = nativeAvailability.get(nativeId);
  if (!nativeBridgeOnline) return "Локальный узел Mora не подключён. Запустите python mora_host.py.";
  if (!state) return "Проверяется состояние приложения…";
  if (state.running) return "Приложение уже запущено в отдельном нативном окне.";
  if (state.available) return "Сборка обнаружена. Приложение готово к запуску.";
  return state.status_message || "Репозиторий или исполняемая сборка не найдены.";
}

function nativePanelMarkup(nativeId) {
  const app = nativeApps[nativeId];
  const state = nativeAvailability.get(nativeId);
  const launchLabel = state?.running ? "Уже запущено" :
    state?.available ? "Запустить нативное приложение" : "Проверка готовности…";
  const disabled = !nativeBridgeOnline || !state?.available || state.running;
  return '<p class="window-kicker">NATIVE WORKSPACE · ОТДЕЛЬНЫЙ ПРОЦЕСС</p>' +
    '<h2 class="window-heading">' + app.name + '</h2>' +
    '<p class="window-copy">' + app.description + '</p>' +
    '<div class="native-runtime-card"><span class="notice-dot"></span>' +
    '<span data-native-detail-status="' + nativeId + '">' + nativeAvailabilityMessage(nativeId) + '</span></div>' +
    '<div class="native-panel-actions">' +
    '<button class="action-button native-launch-button" data-action="launch-native" data-native-id="' + nativeId + '"' +
    (disabled ? ' disabled' : '') + '>' + launchLabel + '</button>' +
    '<a href="' + app.repository + '" target="_blank" rel="noopener noreferrer">Репозиторий ↗</a>' +
    '</div>' +
    '<p class="window-copy">Mora передаёт запрос локальному launcher с фиксированной точкой входа. Команды из браузера и манифестов не исполняются. Нативное приложение открывается в отдельном окне операционной системы.</p>';
}

async function refreshNativeApps() {
  try {
    const response = await fetch("/api/apps", { cache: "no-store" });
    if (!response.ok) throw new Error("Локальный узел не ответил.");
    const payload = await response.json();
    nativeBridgeOnline = true;
    nativeAvailability.clear();
    for (const app of payload.apps || []) {
      nativeAvailability.set(app.id, app);
    }
  } catch {
    nativeBridgeOnline = false;
    nativeAvailability.clear();
  }

  document.querySelectorAll("[data-native-status]").forEach((element) => {
    const state = nativeAvailability.get(element.dataset.nativeStatus);
    element.textContent = nativeAvailabilityMessage(element.dataset.nativeStatus);
    element.classList.toggle("native-ready", Boolean(state?.available));
  });

  document.querySelectorAll("[data-native-detail-status]").forEach((element) => {
    element.textContent = nativeAvailabilityMessage(element.dataset.nativeDetailStatus);
  });

  document.querySelectorAll('[data-action="launch-native"]').forEach((button) => {
    const state = nativeAvailability.get(button.dataset.nativeId);
    button.disabled = !nativeBridgeOnline || !state?.available || Boolean(state.running);
    button.textContent = state?.running ? "Уже запущено" :
      state?.available ? "Запустить нативное приложение" :
      nativeBridgeOnline ? "Сборка недоступна" : "Локальный launcher offline";
  });

  const counter = document.getElementById("native-tools-count");
  if (counter) {
    const total = Object.keys(nativeApps).length;
    const ready = Array.from(nativeAvailability.values()).filter((app) => app.available).length;
    counter.textContent = nativeBridgeOnline ? ready + " из " + total + " готовы" : "launcher offline";
  }
}

async function launchNativeApp(nativeId, button) {
  const state = nativeAvailability.get(nativeId);
  const app = nativeApps[nativeId];
  if (!app) return;
  if (!nativeBridgeOnline || !state?.available) {
    showToast(nativeAvailabilityMessage(nativeId));
    return;
  }

  button.disabled = true;
  button.textContent = "Запуск…";
  try {
    await syncNativeThemePreference();
    const response = await fetch("/api/launch/" + encodeURIComponent(nativeId), {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: "{}"
    });
    const result = await response.json().catch(() => ({}));
    if (!response.ok) throw new Error(result.error || "Не удалось запустить приложение.");
    showToast(result.message || app.name + " запускается в отдельном окне.");
    await refreshNativeApps();
  } catch (error) {
    const status = windowLayer.querySelector(
      '[data-window="' + app.appId + '"] [data-native-detail-status]'
    );
    if (status) status.textContent = error.message;
    button.disabled = false;
    button.textContent = "Повторить запуск";
    showToast(error.message || "Ошибка запуска нативного приложения.");
  }
}

function embeddedWebPanel(appId) {
  const src = "../prototype/mora-home.html?app=" + encodeURIComponent(appId) +
    "&embed=1&theme=" + encodeURIComponent(preferences.appearance.theme);
  return '<iframe class="embedded-web-app" title="' + appDefinitions[appId].name +
    ' — веб-приложение Mora" src="' + src +
    '" loading="eager" allow="microphone; camera; display-capture; clipboard-read; clipboard-write" referrerpolicy="same-origin"></iframe>';
}

function syncEmbeddedWebThemes() {
  windowLayer.querySelectorAll(".embedded-web-app").forEach((frame) => {
    frame.contentWindow?.postMessage({
      type: "mora:theme",
      theme: preferences.appearance.theme
    }, location.origin);
  });
}

function commonsPanelMarkup() {
  const filters = MORA_COMMONS_CATEGORIES.map((category) =>
    '<button class="commons-filter" type="button" data-commons-filter="' + category.id +
    '" aria-pressed="false">' + category.title + '</button>'
  ).join("");

  return '<p class="window-kicker">MORA COMMONS · ЕДИНЫЙ КАТАЛОГ</p>' +
    '<h2 class="window-heading">Пространство возможностей</h2>' +
    '<p class="commons-intro">Пятнадцать направлений собраны по задачам, а не по полу. Каждый инструмент открыт каждому пользователю. Настраивайте каталог под свои интересы.</p>' +
    '<label class="commons-search"><span aria-hidden="true">⌕</span><input type="search" data-commons-search placeholder="Поиск по названию, функциям и ключевым словам" aria-label="Поиск приложений Mora Commons"></label>' +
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
    "Статус: спецификация. Каталог Mora Commons работает, но отдельный исполняемый модуль этого приложения ещё не подключён."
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

function panelMarkup(appId) {
  if (webAppIds.has(appId)) return embeddedWebPanel(appId);
  switch (appId) {
    case "native-reaper":
      return nativePanelMarkup("reaper");
    case "native-oplague":
      return nativePanelMarkup("oplague");
    case "native-ventusample":
      return nativePanelMarkup("ventusample");
    case "native-pytyliki":
      return nativePanelMarkup("pytyliki");
    case "cockos":
      return '<p class="window-kicker">АУДИОЦЕНТР · ДЕМО</p>' +
        '<h2 class="window-heading">Звук под контролем</h2>' +
        '<div class="control-row"><div class="control-copy"><strong>Системная громкость</strong><span>Общий уровень выхода</span></div><input type="range" min="0" max="100" value="72" data-range="volume"><span class="value-label" data-range-value="volume">72%</span></div>' +
        '<div class="control-row"><div class="control-copy"><strong>Микрофон</strong><span>Входной уровень</span></div><input type="range" min="0" max="100" value="58" data-range="mic"><span class="value-label" data-range-value="mic">58%</span></div>' +
        '<div class="control-row"><div class="control-copy"><strong>Запись</strong><span data-record-status>Готово к записи · 00:00</span></div><button class="action-button" data-action="record"><span class="record-dot"></span><span data-record-label>Начать запись</span></button></div>' +
        '<p class="window-copy">Показатели демонстрационные. Управление реальными аудиоустройствами появится через системный аудиосервис DuckOS.</p>';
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
      return '<p class="window-kicker">ILLIDIA · УНИВЕРСАЛЬНАЯ ИГРОВАЯ БИБЛИОТЕКА</p>' +
        '<h2 class="window-heading">Все игры в одном месте</h2>' +
        '<div class="system-notice"><span class="notice-dot"></span><span>Локальный движок Illidia добавлен в DuckOS: единая SQLite-библиотека, импорт магазинов, ручное добавление, профили запуска, проверка SHA-256 и журналы сеансов.</span></div>' +
        '<div class="setting-block"><strong>Официальные магазины</strong><span>Локальное обнаружение установленных игр Steam, Epic Games Store и GOG. Запуск через URI клиента сохраняет ответственность магазина за оверлеи и облачные сохранения.</span></div>' +
        '<div class="setting-block"><strong>Сторонние и неподписанные сборки</strong><span>Сканирование выбранных папок и ручное добавление EXE/ELF. Неподписанный или непроверенный файл получает предупреждение и требует явного подтверждения первого запуска для текущего SHA-256.</span></div>' +
        '<div class="setting-block"><strong>Профили и Bridge</strong><span>Отдельные аргументы, рабочая папка, переменные окружения, runtime-команда Wine/Proton и префикс для каждой игры. Профиль не загружает DLL и не меняет драйверы.</span></div>' +
        '<div class="system-notice warning"><span class="notice-dot"></span><span>Окно Mora работает в браузере и пока не подключено к нативному IPC-брокеру. Запуск, сканирование дисков и управление процессами выполняются локальным инструментом Illidia, а не этой веб-панелью.</span></div>' +
        '<div class="setting-block"><strong>Быстрые команды</strong><span>illidia discover --import-stores<br>illidia scan ~/Games<br>illidia list<br>illidia inspect GAME_ID<br>illidia launch GAME_ID</span></div>' +
        '<div class="approval-actions"><a class="action-button" href="https://github.com/Ivan-VHS/DuckOS/blob/feat/illidia-universal-game-launcher/docs/ILLIDIA_GAME_LAUNCHER.md" target="_blank" rel="noopener noreferrer">Инструкция Illidia ↗</a>' +
        '<a class="subtle-button" href="https://github.com/Ivan-VHS/DuckOS/tree/feat/illidia-universal-game-launcher/duckos/illidia" target="_blank" rel="noopener noreferrer">Исходный код ↗</a></div>' +
        '<p class="window-copy">Store-адаптеры Steam/Epic/GOG работают по локальным манифестам. Battle.net, EA и другие клиенты можно зарегистрировать вручную; автоматическое обнаружение этих магазинов пока не заявляется.</p>';
    case "unify":
      return '<p class="window-kicker">ПОДКЛЮЧЕНИЯ · ДЕМО</p><h2 class="window-heading">Ваши устройства</h2>' +
        '<div class="device-list">' +
        '<div class="device-row"><span class="device-symbol">▣</span><div class="device-copy"><strong>Ноутбук Mora</strong><span>Основное устройство · Wi-Fi</span></div><span class="device-state">ONLINE</span></div>' +
        '<div class="device-row"><span class="device-symbol">♫</span><div class="device-copy"><strong>Беспроводные наушники</strong><span>Аудио · Bluetooth</span></div><button class="switch" role="switch" aria-checked="true" aria-label="Беспроводные наушники"></button></div>' +
        '<div class="device-row"><span class="device-symbol">⌘</span><div class="device-copy"><strong>Геймпад</strong><span>Игровой контроллер · Bluetooth</span></div><button class="switch" role="switch" aria-checked="false" aria-label="Геймпад"></button></div>' +
        '<div class="device-row"><span class="device-symbol">▤</span><div class="device-copy"><strong>Внешний дисплей</strong><span>Экран · HDMI</span></div><button class="switch" role="switch" aria-checked="true" aria-label="Внешний дисплей"></button></div>' +
        '</div><p class="window-copy" data-device-status>Подключённые устройства показаны условно. Сканирование оборудования не выполняется.</p>';
    case "mora-boost":
      return '<p class="window-kicker">MORA BOOST · OPLAGUE GAMING LAB</p>' +
        '<h2 class="window-heading">Игровая производительность под контролем</h2>' +
        '<div class="system-notice"><span class="notice-dot"></span><span>Здесь собраны реальные локальные измерения OPlague. Mora остаётся единым рабочим столом, но браузер не притворяется драйвером или аппаратным брокером.</span></div>' +
        '<div class="setting-block"><strong>Точное состояние оборудования</strong><span>Полные PCI/USB PnP ID, SUBSYS, REV, INF и версии драйверов; локальный SHA-256 отпечаток и атомарный снимок перед изменениями.</span></div>' +
        '<div class="setting-block"><strong>Обратимый игровой сеанс</strong><span>Нативный OPlague после подтверждения временно включает штатный план питания Windows и восстанавливает прежний, если он не менялся извне.</span></div>' +
        '<div class="setting-block"><strong>Телеметрия и стабильность</strong><span>NVIDIA nvidia-smi: температура, загрузка, VRAM, мощность и частоты; Windows WHEA/Display 4101; CSV frametime, средний FPS, 1%/0.1% low и p99.</span></div>' +
        '<div class="setting-block"><strong>Проверенные профили</strong><span>Локальный кэш только подтверждённых профилей по точной связке «игра + железо + версия драйвера». Деградация бенчмарка вызывает guarded restore плана питания.</span></div>' +
        '<div class="system-notice warning"><span class="notice-dot"></span><span>Прямой доступ Mora к PCI/GPU, установке драйверов, реестру, BIOS, IRQ/MSI, службам и сетевому стеку не включён. Нативный IPC DuckOS пока описан контрактом, но не реализован.</span></div>' +
        '<div class="approval-actions">' +
        '<a class="action-button" href="https://github.com/Ivan-VHS/OPlague" target="_blank" rel="noopener noreferrer">Открыть OPlague ↗</a>' +
        '<a class="subtle-button" href="https://github.com/Ivan-VHS/OPlague/blob/main/docs/GAMING_PERFORMANCE_WORKBENCH.md" target="_blank" rel="noopener noreferrer">Документация ↗</a>' +
        '</div>' +
        '<p class="window-copy">Сама браузерная панель не меняет настройки компьютера. Для снимка, телеметрии и игрового режима откройте нативное Windows-приложение OPlague.</p>';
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
        '<div class="update-state"><span class="state-mark">↶</span><div><strong>Системный updater не подключён</strong><span>Атомарные A/B-образы и откат — целевая архитектура DuckOS.</span></div></div>' +
        '<div class="recovery-card"><strong>Точка восстановления Mora</strong><span data-recovery-status>' + recoveryStatus() + '</span>' +
        '<div class="approval-actions"><button class="action-button" data-action="save-recovery">Сохранить профиль</button>' +
        '<button class="subtle-button" data-action="restore-recovery">Восстановить</button></div></div>' +
        '<button class="wide-action" data-action="preview-update">Проверить план обновления</button>' +
        '<div class="intent-status" data-update-preview>Проверка только сформирует локальный план. Скачивания и установки не будет.</div>' +
        '<p class="window-copy">Сейчас сохраняются только настройки Mora в локальном хранилище браузера — не раздел ОС, приложения или пользовательские файлы.</p>';
    case "runtime":
      return '<p class="window-kicker">BRIDGE · HOST RUNTIME</p><h2 class="window-heading">Windows и игровые приложения</h2>' +
        '<p class="window-copy">Проверка заголовка работает локально. Реальный запуск выполняет подключённый native host-agent через API операционной системы, Wine, DOSBox или QEMU — не браузер и не shell-команда.</p>' +
        '<label class="file-picker">Проверить заголовок<input type="file" data-executable-file accept=".exe,.dll,.so"></label>' +
        '<div class="inspection-report" data-runtime-report>Файл ещё не выбран.</div>' +
        '<div class="setting-block"><strong>Инструменты DuckOS</strong><span>После установки пакета duckos-build-tools в среде разработки:</span>' +
        '<div class="system-notice"><span class="notice-dot"></span><span>duckos inspect-pe ./game.exe — заголовки PE32/PE32+, секции и импортируемые DLL</span></div>' +
        '<div class="system-notice"><span class="notice-dot"></span><span>duckos prefix-create ./prefixes game --architecture x86_64 — отдельный профиль игры</span></div>' +
        '<div class="system-notice"><span class="notice-dot"></span><span>duckos compat-diagnose ./game.exe --prefix ./prefixes/game — поиск отсутствующих DLL</span></div>' +
        '<div class="system-notice"><span class="notice-dot"></span><span>duckos compat-plan ./game.exe --prefix ./prefixes/game — отчёт о блокерах запуска</span></div>' +
        '<div class="system-notice"><span class="notice-dot"></span><span>duckos bridge runtimes — поиск Wine, Proton, CrossOver, Bottles, Box64 и QEMU без запуска этих программ</span></div>' +
        '<div class="system-notice"><span class="notice-dot"></span><span>duckos bridge plan ./game.exe --purpose game --compat-data PATH — подготовка структуры команды Proton без её выполнения</span></div></div>' +
        '<div class="system-notice warning"><span class="notice-dot"></span><span>Реальный запуск EXE пока заблокирован: в DuckOS ещё нет NT process manager, Win32 API runtime и DirectX/Vulkan backend. Автозагрузка DLL, драйверов и обход античитов не выполняются.</span></div>' +
        '<p class="window-copy">Создание профиля пока формирует только изолированную структуру и manifest. Это фундамент совместимости, а не готовая замена Wine.</p>';
    case "workspace":
      return '<p class="window-kicker">CONTROL · WORKSPACE</p><h2 class="window-heading">Рабочая среда Mora</h2>' +
        '<div class="setting-block"><strong>Цветовая палитра</strong><span>Пять согласованных наборов для всей оболочки. Выбор сохраняется локально.</span>' +
        paletteChoicesMarkup() + '</div>' +
        '<div class="setting-block"><strong>Профиль ресурсов</strong><span>Локальная настройка оболочки, не планировщик ядра</span>' +
        '<div class="profile-options">' + profileButton("saver", "Экономия") + profileButton("balanced", "Баланс") + profileButton("performance", "Производительность") + '</div></div>' +
        '<div class="permission-row"><div class="permission-copy"><strong>Режим фокуса</strong><span>Приглушить второстепенные элементы оболочки</span></div><button class="permission-toggle" data-setting="focusMode" aria-pressed="' + String(preferences.focusMode) + '">' + (preferences.focusMode ? "Включено" : "Выключено") + '</button></div>' +
        '<div class="permission-row"><div class="permission-copy"><strong>Снижение движения</strong><span>Убрать декоративные переходы и перемещения</span></div><button class="permission-toggle" data-setting="reducedMotion" aria-pressed="' + String(preferences.appearance.reducedMotion) + '">' + (preferences.appearance.reducedMotion ? "Включено" : "Выключено") + '</button></div>' +
        '<div class="system-notice"><span class="notice-dot"></span><span>Адаптивная сетка и настройки доступности работают в оболочке. Аппаратные профили, VRR и NPU-планирование требуют native services.</span></div>' +
        '<p class="window-copy">Настройки хранятся локально в профиле браузера и могут быть сброшены очисткой данных сайта.</p>';
    case "provenance":
      return '<p class="window-kicker">PROOF · FILE ORIGIN</p><h2 class="window-heading">Проверка файла</h2>' +
        '<p class="window-copy">SHA-256 вычисляется локально в браузере. Это помогает сравнить контрольные суммы, но не подтверждает автора или подлинность содержимого.</p>' +
        '<label class="file-picker">Выбрать файл для проверки<input type="file" data-provenance-file></label>' +
        '<div class="inspection-report" data-provenance-report>Файл ещё не выбран.</div>' +
        '<div class="system-notice warning"><span class="notice-dot"></span><span>Проверка подписей и C2PA provenance manifest пока не реализована. Не считайте хеш криптографическим подтверждением происхождения.</span></div>';
    case "mora-commons":
      return commonsPanelMarkup();
    default:
      return renderPersonalApp(appId);
  }
}

function copyCompatibilityText(command, status) {
  if (!command) return;
  if (!navigator.clipboard || typeof navigator.clipboard.writeText !== "function") {
    status.textContent = "Команда готова. Выделите и скопируйте её из поля выше вручную.";
    return;
  }
  navigator.clipboard.writeText(command).then(() => {
    status.textContent = "Команда скопирована. Она ещё не выполнялась — запустите её в терминале.";
    showToast("Команда скопирована");
  }).catch(() => {
    status.textContent = "Не удалось получить доступ к буферу обмена. Скопируйте команду вручную.";
  });
}

function updateClock() {
  const now = new Date();
  const time = new Intl.DateTimeFormat("ru-RU", { hour: "2-digit", minute: "2-digit" }).format(now);
  const date = new Intl.DateTimeFormat("ru-RU", { weekday: "long", day: "numeric", month: "long", year: "numeric" }).format(now);
  document.getElementById("hero-clock").textContent = time;
  document.getElementById("status-time").textContent = time;
  document.getElementById("hero-date").textContent = date.charAt(0).toLocaleUpperCase("ru-RU") + date.slice(1);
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
    activeAppLabel.textContent = "Рабочий стол";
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

function openApp(appId) {
  if (appId === "mora-belle") {
    window.location.assign("./belle/index.html");
    return;
  }
  const definition = appDefinitions[appId];
  if (!definition) return;
  if (definition.entryPoint) {
    window.location.assign(definition.entryPoint);
    return;
  }
  let appWindow = windowLayer.querySelector('[data-window="' + appId + '"]');
  if (appWindow) {
    focusWindow(appWindow);
    return;
  }

  appWindow = document.createElement("section");
  appWindow.className = "app-window";
  appWindow.dataset.window = appId;
  appWindow.setAttribute("role", "dialog");
  appWindow.setAttribute("aria-modal", "false");
  appWindow.setAttribute("aria-label", definition.name);
  appWindow.style.setProperty("--accent", definition.color);
  appWindow.style.zIndex = String(++nextZIndex);
  appWindow.innerHTML =
    '<header class="window-titlebar"><span class="window-app-icon">' + definition.glyph + '</span><span class="window-title">' + definition.name + '</span><button class="window-close" data-action="close" aria-label="Закрыть окно">×</button></header>' +
    '<div class="window-body">' + panelMarkup(appId) + '</div>';
  windowLayer.appendChild(appWindow);
  if (appId === "mora-commons") initializeCommonsPanel(appWindow);

  const left = Math.max(16, Math.round((window.innerWidth - appWindow.offsetWidth) / 2));
  const top = Math.max(16, Math.round((window.innerHeight - appWindow.offsetHeight) / 2) - 14);
  appWindow.style.left = left + "px";
  appWindow.style.top = top + "px";
  appWindow.style.transform = "none";
  focusWindow(appWindow);
  appWindow.querySelector(".window-close").focus();
  showToast(definition.name + " открыто");
}

window.addEventListener("message", (event) => {
  if (event.origin !== location.origin || event.data?.type !== "mora:close-app") return;
  const frame = Array.from(windowLayer.querySelectorAll(".embedded-web-app"))
    .find((item) => item.contentWindow === event.source);
  if (frame) closeWindow(frame.closest(".app-window"));
});

function closeWindow(appWindow) {
  if (!appWindow) return;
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
  const themeToggle = event.target.closest('[data-action="toggle-theme"]');
  if (themeToggle) {
    const currentIndex = paletteDefinitions.findIndex((palette) => palette.id === preferences.appearance.theme);
    const nextPalette = paletteDefinitions[(currentIndex + 1) % paletteDefinitions.length];
    selectPalette(nextPalette.id);
    return;
  }

  const paletteChoice = event.target.closest("[data-palette]");
  if (paletteChoice) {
    selectPalette(paletteChoice.dataset.palette);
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

  const compatibilityAction = event.target.closest("[data-compat-action]");
  if (compatibilityAction) {
    const owner = compatibilityAction.closest(".app-window");
    const value = (selector) => owner.querySelector(selector)?.value || "";
    try {
      const action = compatibilityAction.dataset.compatAction;
      const command = buildCompatibilityCommand(action, {
        architecture: value("[data-compat-arch]"),
        engine: value("[data-compat-engine]"),
        prefix: action === "install-component"
          ? value("[data-compat-prefix-component]")
          : action === "launch"
            ? value("[data-compat-prefix-launch]")
            : value("[data-compat-prefix]"),
        compatData: value("[data-compat-compatdata]"),
        executable: value("[data-compat-executable]"),
        component: value("[data-compat-component]"),
        manager: value("[data-compat-manager]"),
        diskPath: value("[data-compat-reactos-disk]"),
        sizeGiB: value("[data-compat-reactos-size]"),
        reactosDisk: value("[data-compat-reactos-disk]"),
        reactosIso: value("[data-compat-reactos-iso]"),
        reactosMemory: value("[data-compat-reactos-memory]"),
        reactosCpus: value("[data-compat-reactos-cpus]")
      });
      const output = owner.querySelector("[data-compat-command-output]");
      const status = owner.querySelector("[data-compat-status]");
      const copyButton = owner.querySelector("[data-compat-copy]");
      output.value = command;
      copyButton.disabled = false;
      status.textContent = "Команда сформирована. Выполните её в терминале DuckOS после проверки параметров.";
      copyCompatibilityText(command, status);
    } catch (error) {
      owner.querySelector("[data-compat-status]").textContent =
        error.message || "Не удалось сформировать команду.";
    }
    return;
  }

  const compatibilityCopy = event.target.closest("[data-compat-copy]");
  if (compatibilityCopy) {
    const owner = compatibilityCopy.closest(".app-window");
    const output = owner.querySelector("[data-compat-command-output]");
    copyCompatibilityText(output.value, owner.querySelector("[data-compat-status]"));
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
      setRecoveryStatus("Профиль Mora сохранён: " + new Date(snapshot.createdAt).toLocaleString("ru-RU"));
      showToast("Точка настроек Mora сохранена");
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
        setRecoveryStatus("Нет действительной точки восстановления настроек Mora.");
        return;
      }
      preferences = normalizePreferences(snapshot.preferences);
      persistPreferences();
      updateSecurityPanel();
      updateWorkspacePanel();
      setRecoveryStatus("Настройки Mora восстановлены из точки от " + new Date(snapshot.createdAt).toLocaleString("ru-RU"));
      showToast("Профиль Mora восстановлен");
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
  const compatibilityEngine = event.target.closest("[data-compat-engine]");
  if (compatibilityEngine) {
    const panel = compatibilityEngine.closest(".app-window");
    panel.querySelector("[data-compat-prefix-wrap]").hidden = compatibilityEngine.value !== "wine";
    panel.querySelector("[data-compat-compatdata-wrap]").hidden = compatibilityEngine.value !== "proton";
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
      report.textContent = file.name + "\n" + file.size.toLocaleString("ru-RU") + " байт\n" +
        result.format + " · " + result.architecture + "\n" + result.detail;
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

installPersonalSuite();
window.addEventListener("mora:open-app", (event) => {
  const appId = event.detail && event.detail.appId;
  if (appId && appDefinitions[appId]) openApp(appId);
});

applyPreferences();
updateClock();
window.setInterval(updateClock, 1000);
updateActiveApp();
syncNativeThemePreference();
refreshNativeApps();
window.addEventListener("focus", refreshNativeApps);
document.addEventListener("visibilitychange", () => {
  if (!document.hidden) refreshNativeApps();
});

if ("serviceWorker" in navigator &&
    (location.protocol === "https:" || location.hostname === "localhost" || location.hostname === "127.0.0.1")) {
  window.addEventListener("load", () => {
    navigator.serviceWorker.register("./service-worker.js").catch(() => {
      // The desktop remains usable when offline installation is unavailable.
    });
  });
}