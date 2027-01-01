"use strict";

const $ = (selector, root = document) => root.querySelector(selector);
const $$ = (selector, root = document) => Array.from(root.querySelectorAll(selector));
const screens = $$(".screen");
const navItems = $$(".nav-item[data-screen]");
const lockScreen = $("#lock");
const bottomNav = $("#bottom-nav");
const homeApps = $("#home-apps");
const library = $("#library");
const panelContent = $("#panel-content");
const toast = $("#toast");

const STORAGE_KEY = "dak.anthem.mobile-shell.v1";
const defaultPreferences = { theme: "dark", reduceMotion: false, highContrast: false };
let preferences = { ...defaultPreferences };
let apps = [];
let toastTimer = 0;
let returnScreen = "apps";

const shortcuts = [
  { id: "abriganza", lookup: "Abriganza", name: "Файлы", glyph: "▤", category: "Файлы", summary: "Обзор файлов и архивов. Реальный доступ к файловой системе требует Android-провайдера и выбранных пользователем URI." },
  { id: "kavun", lookup: "Kavun", name: "Галерея", glyph: "▧", category: "Фото", summary: "Каталог фото и изображений. Доступ к оригиналам и импорт требуют отдельного разрешения и нативного провайдера." },
  { id: "camera", lookup: "Camera", name: "Камера", glyph: "◉", category: "Медиа", summary: "Мобильная карточка камеры. Эта PWA не запрашивает доступ к камере и не обещает съёмку без нативного адаптера.", statusLabel: "ПРОВАЙДЕР НЕ ПОДКЛЮЧЁН" },
  { id: "repo-ventusample", lookup: "VentuSample", name: "VentuSample", glyph: "〽", category: "Аудио", summary: "Единственный владелец аудио/DSP в экосистеме Duck. Android companion поддерживает ограниченный офлайн PCM preview; PWA не воспроизводит аудио." },
  { id: "duckmarket", lookup: "DuckMarket", name: "DuckMarket", glyph: "▣", category: "Магазин", summary: "Концепт каталога приложений. Установка пакетов и проверка подписей требуют будущего системного сервиса.", statusLabel: "КАТАЛОГ · УСТАНОВКА НЕ ДОСТУПНА" },
  { id: "settings", lookup: "Settings", name: "Настройки", glyph: "⚙", category: "Система", summary: "Настройки мобильной оболочки Duck Anthem." },
  { id: "security", lookup: "Security", name: "Безопасность", glyph: "⬡", category: "Защита", summary: "Карточка состояния безопасности. Реальное сканирование, карантин и исправление требуют подключённого нативного провайдера.", statusLabel: "СКАНЕР НЕ ПОДКЛЮЧЁН" },
  { id: "illidia", lookup: "Illidia", name: "Illidia", glyph: "⌘", category: "Игры", summary: "Каталог игр и совместимости. Эта PWA не запускает бинарные файлы или игровые процессы." },
  { id: "repo-reaper", lookup: "Reaper", name: "Reaper IDE", glyph: "R", category: "Разработка", summary: "Мобильная карточка Reaper. Полная среда разработки остаётся в собственном проекте и не подменяется браузерным макетом." },
  { id: "repo-pytyliki", lookup: "Pytyliki", name: "Pytyliki", glyph: "010", category: "Инструменты", summary: "Мобильная карточка Pytyliki. Нативный companion ограничен read-only снимком CPU topology и памяти." },
  { id: "jora", lookup: "Jora", name: "Jora", glyph: "J", category: "Приложения", summary: "Точка входа Jora в мобильной библиотеке. Запуск отдельного приложения требует подключённого mobile target.", statusLabel: "MOBILE PORT REQUIRED" },
  { id: "mora", lookup: "Mora", name: "Mora", glyph: "◫", category: "Оболочка", summary: "Mora остаётся центральной desktop/session оболочкой Duck. Здесь показана мобильная companion-поверхность." }
];

function showToast(message) {
  if (!toast) return;
  toast.textContent = message;
  toast.classList.add("show");
  clearTimeout(toastTimer);
  toastTimer = setTimeout(() => toast.classList.remove("show"), 2600);
}

function showScreen(id) {
  if (id === "lock") {
    lockScreen.hidden = false;
    bottomNav.hidden = true;
  } else {
    lockScreen.hidden = true;
    bottomNav.hidden = false;
  }
  screens.forEach(screen => screen.classList.toggle("hidden", screen.id !== id));
  navItems.forEach(item => item.classList.toggle("active", item.dataset.screen === id));
  if (id !== "panel") returnScreen = id === "about" ? "settings" : "apps";
  window.scrollTo({ top: 0, behavior: preferences.reduceMotion ? "auto" : "smooth" });
}

function updateClock() {
  const now = new Date();
  const time = now.toLocaleTimeString("ru-RU", { hour: "2-digit", minute: "2-digit" });
  const date = now.toLocaleDateString("ru-RU", { weekday: "long", day: "numeric", month: "long" });
  $("#status-clock").textContent = time;
  $("#lock-clock").textContent = time;
  $("#lock-date").textContent = date.charAt(0).toLocaleUpperCase("ru-RU") + date.slice(1);
}

async function updateBattery() {
  const target = $("#battery-state");
  if (!target) return;
  try {
    if (typeof navigator.getBattery !== "function") throw new Error("unsupported");
    const battery = await navigator.getBattery();
    const render = () => { target.textContent = "BATTERY " + Math.round(battery.level * 100) + "%"; };
    render();
    battery.addEventListener("levelchange", render);
  } catch (_) {
    target.textContent = "BATTERY —";
  }
}

function element(tag, className, value) {
  const node = document.createElement(tag);
  if (className) node.className = className;
  if (value !== undefined) node.textContent = String(value);
  return node;
}

function normalizeCatalogue(catalogue) {
  const normalize = item => ({
    id: item.id,
    name: item.name || item.id,
    category: item.category || item.domain || "Приложение",
    summary: item.summary || item.detail || "Описание для этого модуля пока не указано.",
    statusLabel: item.mobileStatusLabel || item.status || "CATALOGUE ENTRY",
    mobileFeatures: Array.isArray(item.mobileFeatures) ? item.mobileFeatures : [],
    limitations: Array.isArray(item.limitations) ? item.limitations : [],
    repository: item.repository || item.source?.repository || null,
    sourceUrl: item.sourceUrl || item.source?.url || null,
    glyph: "◈"
  });
  return [
    ...(catalogue.builtInApps || []).map(normalize),
    ...(catalogue.repositoryWorkbenches || []).map(normalize),
    ...(catalogue.internalProjects || []).map(normalize),
    ...(catalogue.platformModules || []).map(normalize)
  ];
}

function findShortcut(shortcut) {
  return apps.find(app => app.id === shortcut.id) ||
    apps.find(app => app.name.toLocaleLowerCase() === shortcut.lookup.toLocaleLowerCase()) ||
    { ...shortcut, statusLabel: shortcut.statusLabel || "МОБИЛЬНАЯ ПОВЕРХНОСТЬ" };
}

function makeAppTile(app, label = null) {
  const button = element("button", "app-tile");
  button.type = "button";
  button.dataset.app = app.id;
  const icon = element("span", "app-icon", app.glyph || "◈");
  icon.setAttribute("aria-hidden", "true");
  button.append(icon, element("span", "", label || app.name), element("small", "", app.category || "APP"));
  button.addEventListener("click", () => openApp(app));
  return button;
}

function renderHome() {
  homeApps.replaceChildren();
  shortcuts.forEach(shortcut => {
    const app = findShortcut(shortcut);
    homeApps.append(makeAppTile(app, shortcut.name));
  });
}

function searchable(app) {
  return [app.name, app.category, app.summary, app.statusLabel, ...(app.mobileFeatures || []), ...(app.limitations || [])]
    .filter(Boolean).join(" ").toLocaleLowerCase();
}

function renderApps(query = "") {
  library.replaceChildren();
  const term = query.trim().toLocaleLowerCase();
  const found = apps.filter(app => searchable(app).includes(term));
  if (!found.length) {
    library.append(element("p", "empty-state", "По запросу ничего не найдено."));
  } else {
    found.forEach(app => library.append(makeAppTile(app)));
  }
  $("#catalog-count").textContent = found.length + " / " + apps.length;
}

function appendList(parent, heading, items) {
  if (!Array.isArray(items) || !items.length) return;
  parent.append(element("h3", "panel-subheading", heading));
  const list = element("ul", "panel-list");
  items.forEach(item => list.append(element("li", "", item)));
  parent.append(list);
}

function openApp(appOrId) {
  const app = typeof appOrId === "string"
    ? apps.find(item => item.id === appOrId) || shortcuts.map(findShortcut).find(item => item.id === appOrId)
    : appOrId;
  if (!app) {
    showToast("Карточка приложения недоступна");
    return;
  }
  panelContent.replaceChildren();
  const card = element("article", "panel-card");
  card.append(
    element("div", "eyebrow", (app.category || "APP").toLocaleUpperCase() + " / DUCK ANTHEM"),
    element("h2", "", app.name),
    element("p", "", app.summary || "Описание этого приложения отсутствует.")
  );
  if (app.statusLabel) card.append(element("div", "panel-state", app.statusLabel));
  appendList(card, "ДОСТУПНО В МОБИЛЬНОЙ ВЕРСИИ", app.mobileFeatures);
  appendList(card, "ТЕКУЩИЕ ОГРАНИЧЕНИЯ", app.limitations);
  if (app.repository) {
    const link = element("a", "panel-source", "Исходный проект: " + app.repository);
    link.href = app.sourceUrl || ("https://github.com/" + app.repository);
    link.target = "_blank";
    link.rel = "noopener noreferrer";
    card.append(link);
  }
  if (app.id === "settings") {
    const button = element("button", "unlock-button", "Открыть настройки");
    button.type = "button";
    button.addEventListener("click", () => showScreen("settings"));
    card.append(button);
  }
  panelContent.append(card);
  showScreen("panel");
}

function applyPreferences() {
  document.documentElement.dataset.theme = preferences.theme;
  document.documentElement.dataset.reduceMotion = String(preferences.reduceMotion);
  document.documentElement.dataset.highContrast = String(preferences.highContrast);
  $("#theme-toggle")?.setAttribute("aria-pressed", String(preferences.theme === "light"));
  $("#motion-toggle")?.setAttribute("aria-pressed", String(preferences.reduceMotion));
}

function loadPreferences() {
  try {
    const saved = JSON.parse(localStorage.getItem(STORAGE_KEY) || "null");
    if (saved && saved.version === 1) preferences = { ...defaultPreferences, ...saved };
  } catch (_) {
    preferences = { ...defaultPreferences };
  }
  applyPreferences();
}

function savePreferences() {
  try {
    localStorage.setItem(STORAGE_KEY, JSON.stringify({ version: 1, ...preferences }));
  } catch (_) {
    showToast("Браузер не разрешил сохранить настройку");
  }
}

function togglePreference(key) {
  preferences[key] = !preferences[key];
  applyPreferences();
  savePreferences();
  showToast("Настройка оболочки сохранена");
}

function settingsAction(key) {
  if (key === "apps") {
    showScreen("apps");
    return;
  }
  if (key === "about") {
    showScreen("about");
    return;
  }
  const messages = {
    network: "Сетевой провайдер Android не подключён. Радиомодули не изменялись.",
    devices: "Провайдер Bluetooth/NFC не подключён. Состояние устройств не запрашивалось.",
    security: "Сканер и сервис исправления не подключены. Проверка не запускалась.",
    accounts: "DuckID не подключён к этой PWA. Вход и синхронизация не выполнялись."
  };
  showToast(messages[key] || "Для этого раздела нужен нативный системный сервис");
}

async function loadMobileCatalogue() {
  try {
    const response = await fetch("./catalog/mobile-app-catalog.v1.json", { cache: "no-cache" });
    if (!response.ok) throw new Error("HTTP " + response.status);
    const catalogue = await response.json();
    if (catalogue.contract !== "dak-anthem.mobile-catalog.v1") throw new Error("Unsupported catalogue contract");
    apps = normalizeCatalogue(catalogue);
    renderHome();
    renderApps($("#app-search").value);
  } catch (_) {
    apps = shortcuts.map(shortcut => ({ ...shortcut, statusLabel: shortcut.statusLabel || "ЛОКАЛЬНАЯ КАРТОЧКА" }));
    renderHome();
    renderApps($("#app-search").value);
    showToast("Каталог недоступен · показаны локальные карточки");
  }
}

$("#unlock-button").addEventListener("click", () => showScreen("home"));
let swipeStart = null;
lockScreen.addEventListener("pointerdown", event => { swipeStart = event.clientY; }, { passive: true });
lockScreen.addEventListener("pointerup", event => {
  if (swipeStart !== null && swipeStart - event.clientY > 55) showScreen("home");
  swipeStart = null;
}, { passive: true });
navItems.forEach(item => item.addEventListener("click", () => showScreen(item.dataset.screen)));
$("#view-all").addEventListener("click", () => showScreen("apps"));
$("#back-to-apps").addEventListener("click", () => showScreen("apps"));
$("#profile").addEventListener("click", () => showScreen("about"));
$("#app-search").addEventListener("input", event => renderApps(event.target.value));
$("#theme-toggle").addEventListener("click", () => togglePreference("theme"));
$("#motion-toggle").addEventListener("click", () => togglePreference("reduceMotion"));
$$("[data-setting]").forEach(button => button.addEventListener("click", () => settingsAction(button.dataset.setting)));
$$("[data-back]").forEach(button => button.addEventListener("click", () => showScreen(button.dataset.back)));

updateClock();
updateBattery();
loadPreferences();
loadMobileCatalogue();
window.setInterval(updateClock, 15000);

if ("serviceWorker" in navigator && location.protocol !== "file:") {
  navigator.serviceWorker.register("./sw.js").catch(() => showToast("Offline cache пока недоступен"));
}
