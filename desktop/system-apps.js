import {
  SYSTEM_APPS,
  SYSTEM_APP_IDS,
  parseTerminalCommand,
  validateBackupSnapshot,
  validateSystemAppManifest,
  validateWorkspaceState
} from "./system-app-contract.js";

const WORKSPACE_KEY = "dak.mora.workspaces.v1";
const PREFERENCES_KEY = "dak.mora.system-prefs.v1";
const REQUEST_KEY = "dak.mora.store-requests.v1";
const APP_LOOKUP = new Map(SYSTEM_APPS.flatMap((app) =>
  app.aliases.map((alias) => [alias.toLocaleLowerCase("ru-RU"), app.id])
));
const APP_BY_ID = new Map(SYSTEM_APPS.map((app) => [app.id, app]));

let activeOverlay = null;
let activeCleanup = [];
let previousFocus = null;
let registryState = { ready: false, apps: [], canonical: new Set(), error: "" };

const $ = (selector, root = document) => root.querySelector(selector);
const escapeHTML = (value) => String(value).replace(/[&<>"']/g, (char) => ({
  "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;", "'": "&#39;"
})[char]);

function readJSON(key, fallback) {
  try {
    const value = JSON.parse(localStorage.getItem(key) || "null");
    return value === null ? fallback : value;
  } catch {
    return fallback;
  }
}

function writeJSON(key, value) {
  try {
    localStorage.setItem(key, JSON.stringify(value));
    return true;
  } catch {
    notify("Не удалось сохранить данные: хранилище недоступно или заполнено.");
    return false;
  }
}

function notify(message) {
  const toast = $("#toast");
  if (!toast) return;
  toast.textContent = message;
  toast.classList.add("visible");
  window.clearTimeout(notify.timer);
  notify.timer = window.setTimeout(() => toast.classList.remove("visible"), 3200);
}

function defaultWorkspaces() {
  const createdAt = new Date().toISOString();
  return { version: 1, activeId: "ws-main", workspaces: [
    { id: "ws-main", name: "Основное", createdAt }
  ] };
}

function getWorkspaces() {
  try {
    return validateWorkspaceState(readJSON(WORKSPACE_KEY, defaultWorkspaces()));
  } catch {
    const fallback = defaultWorkspaces();
    writeJSON(WORKSPACE_KEY, fallback);
    return fallback;
  }
}

function defaultPreferences() {
  return { reducedMotion: false, highContrast: false, scale: 1 };
}

function getPreferences() {
  const stored = readJSON(PREFERENCES_KEY, {});
  return {
    reducedMotion: stored.reducedMotion === true,
    highContrast: stored.highContrast === true,
    scale: Number.isFinite(stored.scale) ? Math.min(1.2, Math.max(0.9, stored.scale)) : 1
  };
}

function applyPreferences(value = getPreferences()) {
  document.documentElement.dataset.moraReducedMotion = String(value.reducedMotion);
  document.documentElement.dataset.moraHighContrast = String(value.highContrast);
  document.documentElement.style.setProperty("--mora-app-scale", String(value.scale));
}

async function loadRegistry() {
  try {
    const [suiteResponse, moraResponse] = await Promise.all([
      fetch(new URL("./system-apps.json", import.meta.url), { cache: "no-store" }),
      fetch(new URL("../mora/apps.json", import.meta.url), { cache: "no-store" })
    ]);
    if (!suiteResponse.ok || !moraResponse.ok) throw new Error("Не удалось прочитать локальные реестры Mora.");
    const [suite, mora] = await Promise.all([suiteResponse.json(), moraResponse.json()]);
    const apps = validateSystemAppManifest(suite);
    const canonical = new Set((mora.built_in_apps || []).map((entry) => entry.id));
    for (const app of apps) {
      if (app.canonical_id && !canonical.has(app.canonical_id)) {
        throw new Error("Не найдена каноническая запись приложения " + app.canonical_id + ".");
      }
    }
    registryState = { ready: true, apps, canonical, error: "" };
  } catch (error) {
    registryState = { ready: false, apps: [], canonical: new Set(), error: error.message || "Реестр недоступен." };
  }
  if (activeOverlay?.dataset.appId === "dak-store") renderStore($("#mora-system-content", activeOverlay));
  if (activeOverlay?.dataset.appId === "mora-control-center") renderControlCenter($("#mora-system-content", activeOverlay));
  return registryState;
}

function createOverlay(app) {
  closePanel();
  previousFocus = document.activeElement;
  const overlay = document.createElement("div");
  overlay.className = "mora-system-overlay";
  overlay.dataset.appId = app.id;
  overlay.innerHTML = `
    <section class="mora-system-window" role="dialog" aria-modal="true" aria-labelledby="mora-system-title">
      <header class="mora-system-head">
        <div class="mora-system-brand"><span class="mora-system-mark">D</span><span>Duck <i>/</i> MORA <small>SYSTEM APPLICATIONS</small></span></div>
        <div class="mora-system-app-heading"><span class="mora-system-kicker">${escapeHTML(app.category)} · LOCAL HOST PANEL</span><h1 id="mora-system-title">${escapeHTML(app.name)}</h1><p>${escapeHTML(app.description)}</p></div>
        <button class="mora-system-close" type="button" data-system-close aria-label="Закрыть приложение">×</button>
      </header>
      <div class="mora-system-content" id="mora-system-content"></div>
      <footer class="mora-system-foot"><span>Duck · MORA</span><span>Пользовательская панель · без привилегий ядра</span></footer>
    </section>`;
  document.body.append(overlay);
  overlay.addEventListener("click", (event) => {
    if (event.target === overlay || event.target.closest("[data-system-close]")) closePanel();
  });
  activeOverlay = overlay;
  const close = $("[data-system-close]", overlay);
  close?.focus();
  return $("#mora-system-content", overlay);
}

function closePanel() {
  if (!activeOverlay) return;
  for (const dispose of activeCleanup) {
    try { dispose(); } catch { /* cleanup must not block closing */ }
  }
  activeCleanup = [];
  activeOverlay.remove();
  activeOverlay = null;
  if (previousFocus && typeof previousFocus.focus === "function") previousFocus.focus();
  previousFocus = null;
}

function addCleanup(dispose) {
  activeCleanup.push(dispose);
}

function renderNotice(target, title, message, tone = "neutral") {
  target.insertAdjacentHTML("beforeend", `
    <aside class="mora-system-notice ${tone}">
      <strong>${escapeHTML(title)}</strong><span>${escapeHTML(message)}</span>
    </aside>`);
}

function metric(label, value, detail = "") {
  return `<article class="mora-system-metric"><span>${escapeHTML(label)}</span><strong>${escapeHTML(value)}</strong><small>${escapeHTML(detail)}</small></article>`;
}

function fileSize(bytes) {
  if (!Number.isFinite(bytes) || bytes < 0) return "—";
  if (bytes < 1024) return bytes + " Б";
  const units = ["КиБ", "МиБ", "ГиБ"];
  let size = bytes / 1024;
  let index = 0;
  while (size >= 1024 && index < units.length - 1) { size /= 1024; index += 1; }
  return size.toFixed(size < 10 ? 1 : 0) + " " + units[index];
}

function renderStore(target) {
  if (!target) return;
  const apps = registryState.ready ? registryState.apps : SYSTEM_APPS;
  const requests = new Set(readJSON(REQUEST_KEY, []).filter((id) => SYSTEM_APP_IDS.includes(id)));
  target.innerHTML = `
    <div class="mora-system-toolbar"><div><span class="mora-system-kicker">APP DIRECTORY / 01</span><h2>Каталог приложений</h2><p>Локальные адаптеры Mora и системные панели Duck.</p></div><span class="mora-system-status">${registryState.ready ? "РЕЕСТР ПРОЧИТАН" : "ЛОКАЛЬНЫЙ РЕЖИМ"}</span></div>
    ${registryState.error ? '<div class="mora-system-notice warning"><strong>Реестр недоступен</strong><span>' + escapeHTML(registryState.error) + '</span></div>' : ""}
    <div class="mora-system-app-grid">${apps.map((app) => {
      const definition = APP_BY_ID.get(app.id);
      const queued = requests.has(app.id);
      return `<article class="mora-system-app-card">
        <div class="mora-system-app-icon">${escapeHTML(definition?.icon || "◇")}</div>
        <div class="mora-system-app-copy"><span>${escapeHTML(app.category || definition?.category || "Duck")}</span><h3>${escapeHTML(app.name)}</h3><p>${escapeHTML(app.description || definition?.description || "")}</p></div>
        <div class="mora-system-app-actions"><span class="mora-system-chip">${app.canonical_id ? "КАНОНИЧЕСКОЕ ПРИЛОЖЕНИЕ" : "BROWSER PANEL"}</span><button type="button" class="mora-system-button secondary" data-request="${escapeHTML(app.id)}" ${queued ? "disabled" : ""}>${queued ? "В очереди" : "Запросить подключение"}</button></div>
      </article>`;
    }).join("")}</div>
    <div class="mora-system-footer-note">Запросы сохраняются только в текущем профиле браузера. Установка пакетов и привязка удалённого репозитория приложений не подключены.</div>`;
  target.querySelectorAll("[data-request]").forEach((button) => button.addEventListener("click", () => {
    const id = button.dataset.request;
    const queue = new Set(readJSON(REQUEST_KEY, []));
    queue.add(id);
    if (writeJSON(REQUEST_KEY, [...queue])) {
      button.textContent = "В очереди";
      button.disabled = true;
      notify("Запрос сохранён локально: " + id);
    }
  }));
}

function renderTerminal(target) {
  target.innerHTML = `
    <div class="mora-system-toolbar"><div><span class="mora-system-kicker">REAPER / COMMAND PALETTE</span><h2>Командная строка Mora</h2><p>Только разрешённые команды интерфейса. Произвольное выполнение отключено.</p></div><span class="mora-system-status">ALLOW-LIST</span></div>
    <section class="mora-terminal">
      <div class="mora-terminal-bar"><span></span><span></span><span></span><b>mora://user-session</b></div>
      <div class="mora-terminal-output" id="mora-terminal-output"><p>Duck Reaper Terminal · browser command surface</p><p>Введите <b>help</b> для списка безопасных команд.</p></div>
      <form class="mora-terminal-form" id="mora-terminal-form"><label for="mora-terminal-input">mora $</label><input id="mora-terminal-input" autocomplete="off" spellcheck="false" maxlength="240" aria-label="Команда"><button class="mora-system-button" type="submit">Выполнить</button></form>
    </section>
    <div class="mora-system-footer-note">Команды не запускают Bash, PowerShell, cmd.exe, процессы или интерпретатор Reaper. Терминал управляет только панелями этого интерфейса.</div>`;
  const output = $("#mora-terminal-output", target);
  const form = $("#mora-terminal-form", target);
  const input = $("#mora-terminal-input", target);
  const print = (value, kind = "normal") => {
    const line = document.createElement("p");
    line.className = "mora-terminal-" + kind;
    line.textContent = value;
    output.append(line);
    output.scrollTop = output.scrollHeight;
  };
  form.addEventListener("submit", (event) => {
    event.preventDefault();
    const command = input.value;
    input.value = "";
    print("mora $ " + command, "command");
    const result = parseTerminalCommand(command);
    if (!result.ok) { print(result.message, "error"); return; }
    if (result.action === "clear") { output.replaceChildren(); return; }
    print(result.message, "result");
    if (result.action === "open") window.setTimeout(() => openPanel(result.appId), 120);
  });
  input.focus();
}

function renderWorkspaces(target) {
  let state = getWorkspaces();
  const paint = () => {
    target.innerHTML = `
      <div class="mora-system-toolbar"><div><span class="mora-system-kicker">SESSION / PROFILES</span><h2>Рабочие пространства</h2><p>Изолированные локальные метки для разных контекстов работы.</p></div><span class="mora-system-status">${state.workspaces.length} / 20</span></div>
      <div class="mora-workspace-grid">${state.workspaces.map((item) => `
        <article class="mora-workspace-card ${item.id === state.activeId ? "active" : ""}">
          <span class="mora-workspace-orbit">${item.id === state.activeId ? "●" : "○"}</span><h3>${escapeHTML(item.name)}</h3><small>Создано ${new Date(item.createdAt).toLocaleDateString("ru-RU")}</small>
          <div><button class="mora-system-button secondary" type="button" data-switch="${item.id}" ${item.id === state.activeId ? "disabled" : ""}>${item.id === state.activeId ? "Активно" : "Переключить"}</button><button class="mora-system-icon-button" type="button" data-remove="${item.id}" aria-label="Удалить ${escapeHTML(item.name)}" ${state.workspaces.length === 1 ? "disabled" : ""}>×</button></div>
        </article>`).join("")}</div>
      <form class="mora-system-inline-form" id="mora-workspace-create"><label for="mora-workspace-name">Новое пространство</label><input id="mora-workspace-name" name="name" maxlength="48" required placeholder="Например, Разработка Duck"><button class="mora-system-button" type="submit" ${state.workspaces.length >= 20 ? "disabled" : ""}>Создать</button></form>
      <div class="mora-system-footer-note">Сохраняются только названия, идентификаторы и активный выбор. Окна и процессы между профилями не изолируются.</div>`;
    target.querySelectorAll("[data-switch]").forEach((button) => button.addEventListener("click", () => {
      state = { ...state, activeId: button.dataset.switch };
      if (writeJSON(WORKSPACE_KEY, state)) { paint(); notify("Активное пространство изменено."); }
    }));
    target.querySelectorAll("[data-remove]").forEach((button) => button.addEventListener("click", () => {
      if (state.workspaces.length <= 1) return;
      state.workspaces = state.workspaces.filter((item) => item.id !== button.dataset.remove);
      if (state.activeId === button.dataset.remove) state.activeId = state.workspaces[0].id;
      if (writeJSON(WORKSPACE_KEY, state)) { paint(); notify("Рабочее пространство удалено."); }
    }));
    $("#mora-workspace-create", target).addEventListener("submit", (event) => {
      event.preventDefault();
      const field = $("#mora-workspace-name", target);
      const name = field.value.trim();
      if (!name || state.workspaces.length >= 20) return;
      const id = "ws-" + Math.random().toString(36).slice(2, 10);
      state.workspaces.push({ id, name, createdAt: new Date().toISOString() });
      state.activeId = id;
      if (writeJSON(WORKSPACE_KEY, state)) { paint(); notify("Пространство создано."); }
    });
  };
  paint();
}

function renderControlCenter(target) {
  if (!target) return;
  const online = navigator.onLine ? "В сети" : "Офлайн";
  const storageAvailable = Boolean(navigator.storage?.estimate);
  const preferences = getPreferences();
  target.innerHTML = `
    <div class="mora-system-toolbar"><div><span class="mora-system-kicker">SYSTEM / OVERVIEW</span><h2>Состояние оболочки</h2><p>Сводка пользовательского browser-hosted слоя Duck.</p></div><span class="mora-system-status">HOST SURFACE</span></div>
    <div class="mora-system-metrics">${metric("Сетевой статус", online, "navigator.onLine")}${metric("Реестр приложений", registryState.ready ? "Доступен" : "Не прочитан", "Локальный JSON")}${metric("Хранилище", storageAvailable ? "Storage API" : "Не раскрывается", "Браузерная квота")}${metric("Профиль", "Локальный", "Без внешней синхронизации")}</div>
    <div class="mora-system-section"><div><span class="mora-system-kicker">SESSION APPEARANCE</span><h3>Параметры интерфейса</h3></div><div class="mora-system-inline-status">Масштаб ${Math.round(preferences.scale * 100)}% · Контраст ${preferences.highContrast ? "повышен" : "обычный"} · Движение ${preferences.reducedMotion ? "снижено" : "стандартное"}</div><button class="mora-system-button" type="button" data-open-settings>Открыть настройки</button></div>
    <div class="mora-system-footer-note">Это центр управления оболочкой, а не аппаратный Control Center ядра. Управление питанием, сетью, драйверами и службами ОС здесь недоступно.</div>`;
  $("[data-open-settings]", target).addEventListener("click", () => openPanel("setupup"));
  if (storageAvailable) {
    navigator.storage.estimate().then((estimate) => {
      const box = target.querySelector(".mora-system-metrics");
      if (!box?.isConnected) return;
      const used = Number.isFinite(estimate.usage) ? fileSize(estimate.usage) : "—";
      const quota = Number.isFinite(estimate.quota) ? fileSize(estimate.quota) : "—";
      box.children[2].querySelector("strong").textContent = used + " / " + quota;
    }).catch(() => {});
  }
}

function renderExpedition(target) {
  target.innerHTML = `
    <div class="mora-system-toolbar"><div><span class="mora-system-kicker">FILES / LOCAL INSPECTOR</span><h2>Экспедиция</h2><p>Выберите файлы или папку. Содержимое не изменяется.</p></div><span class="mora-system-status">READ ONLY</span></div>
    <div class="mora-file-pickers"><label class="mora-system-button" for="mora-expedition-files">Выбрать файлы</label><input id="mora-expedition-files" type="file" multiple><label class="mora-system-button secondary" for="mora-expedition-folder">Выбрать папку</label><input id="mora-expedition-folder" type="file" webkitdirectory multiple></div>
    <div class="mora-file-summary" id="mora-expedition-summary">Файлы пока не выбраны.</div>
    <div class="mora-file-table-wrap"><table class="mora-file-table"><thead><tr><th>Имя</th><th>Тип</th><th>Размер</th><th>Изменён</th></tr></thead><tbody id="mora-expedition-rows"><tr><td colspan="4">Ожидание выбора пользователя.</td></tr></tbody></table></div>
    <div class="mora-system-footer-note">Браузер может скрывать абсолютные пути и некоторые системные метаданные. Это не системный файловый менеджер и он не выполняет операции записи.</div>`;
  const update = (files) => {
    const list = [...files].slice(0, 500);
    const rows = $("#mora-expedition-rows", target);
    rows.replaceChildren();
    if (!list.length) {
      rows.innerHTML = '<tr><td colspan="4">Не выбрано файлов.</td></tr>';
      $("#mora-expedition-summary", target).textContent = "Файлы пока не выбраны.";
      return;
    }
    list.sort((a, b) => (a.webkitRelativePath || a.name).localeCompare(b.webkitRelativePath || b.name));
    let total = 0;
    for (const file of list) {
      total += file.size;
      const row = document.createElement("tr");
      const cells = [file.webkitRelativePath || file.name, file.type || "Не определён", fileSize(file.size),
        file.lastModified ? new Date(file.lastModified).toLocaleString("ru-RU") : "—"];
      cells.forEach((value) => { const cell = document.createElement("td"); cell.textContent = value; row.append(cell); });
      rows.append(row);
    }
    $("#mora-expedition-summary", target).textContent = list.length + " файлов · " + fileSize(total) + " · только чтение" + (files.length > 500 ? " · список ограничен 500 записями" : "");
  };
  $("#mora-expedition-files", target).addEventListener("change", (event) => update(event.target.files));
  $("#mora-expedition-folder", target).addEventListener("change", (event) => update(event.target.files));
}

function renderMonitor(target) {
  const nav = navigator;
  const screen = window.screen;
  const memory = Number.isFinite(nav.deviceMemory) ? nav.deviceMemory + " ГиБ (оценка)" : "Не предоставляется";
  const cpus = Number.isFinite(nav.hardwareConcurrency) ? String(nav.hardwareConcurrency) : "Не предоставляется";
  const connection = nav.connection?.effectiveType || nav.connection?.type || "Не предоставляется";
  const heap = Number.isFinite(performance.memory?.usedJSHeapSize)
    ? fileSize(performance.memory.usedJSHeapSize) + " JS heap"
    : "Не предоставляется";
  target.innerHTML = `
    <div class="mora-system-toolbar"><div><span class="mora-system-kicker">OBSERVABILITY / BROWSER EXPOSED</span><h2>Mora Monitor</h2><p>Только показатели, которые текущий браузер действительно раскрывает.</p></div><span class="mora-system-status">READ ONLY</span></div>
    <div class="mora-system-metrics">
      ${metric("Логические CPU", cpus, "navigator.hardwareConcurrency")}
      ${metric("Память устройства", memory, "Грубая оценка navigator.deviceMemory")}
      ${metric("Сеть", nav.onLine ? "Онлайн" : "Офлайн", "navigator.onLine")}
      ${metric("Тип соединения", connection, "Network Information API")}
      ${metric("JS heap", heap, "Только память JavaScript-процесса")}
      ${metric("Экран", screen ? screen.width + " × " + screen.height : "Не предоставляется", "CSS pixels")}
      ${metric("Pixel ratio", String(window.devicePixelRatio || 1), "devicePixelRatio")}
      ${metric("Время сессии", Math.floor(performance.now() / 1000) + " с", "Время текущей страницы")}
    </div>
    <div class="mora-system-footer-note">Загрузка CPU, температура, расход физической RAM, процессы, GPU и устройства не раскрываются этой веб-поверхности и намеренно не имитируются. Для них нужен отдельный разрешённый нативный сервис.</div>`;
}

function renderKavun(target) {
  target.innerHTML = `
    <div class="mora-system-toolbar"><div><span class="mora-system-kicker">KAVUN / IMAGE GALLERY</span><h2>Локальная галерея</h2><p>Предпросмотр изображений, выбранных в этом сеансе.</p></div><span class="mora-system-status">NO UPLOAD</span></div>
    <div class="mora-file-pickers"><label class="mora-system-button" for="mora-kavun-input">Добавить изображения</label><input id="mora-kavun-input" type="file" accept="image/*" multiple><span class="mora-system-inline-status">Лимит: 60 изображений / 300 МиБ</span></div>
    <div class="mora-image-grid" id="mora-kavun-grid"><div class="mora-system-empty">Выберите изображения для локального просмотра.</div></div>`;
  $("#mora-kavun-input", target).addEventListener("change", (event) => {
    const files = [...event.target.files].filter((file) => file.type.startsWith("image/"));
    const selected = files.slice(0, 60);
    const total = selected.reduce((sum, file) => sum + file.size, 0);
    const grid = $("#mora-kavun-grid", target);
    grid.replaceChildren();
    if (!selected.length) { grid.innerHTML = '<div class="mora-system-empty">Подходящие изображения не выбраны.</div>'; return; }
    if (total > 300 * 1024 * 1024) { grid.innerHTML = '<div class="mora-system-empty warning">Общий размер превышает 300 МиБ. Выберите меньший набор.</div>'; return; }
    if (files.length > 60) notify("Показаны первые 60 изображений.");
    selected.forEach((file) => {
      const url = URL.createObjectURL(file);
      addCleanup(() => URL.revokeObjectURL(url));
      const card = document.createElement("figure");
      card.className = "mora-image-card";
      const image = document.createElement("img");
      image.src = url;
      image.alt = file.name;
      image.loading = "lazy";
      const caption = document.createElement("figcaption");
      caption.textContent = file.name + " · " + fileSize(file.size);
      card.append(image, caption);
      grid.append(card);
    });
  });
}

function renderVisualStudio(target) {
  target.innerHTML = `
    <div class="mora-system-toolbar"><div><span class="mora-system-kicker">VHS / VISUAL ASSET BOARD</span><h2>Visual Studio</h2><p>Контактный лист для изображений и беззвучного видео-предпросмотра.</p></div><span class="mora-system-status">VISUAL ONLY</span></div>
    <div class="mora-file-pickers"><label class="mora-system-button" for="mora-vhs-input">Добавить медиа</label><input id="mora-vhs-input" type="file" accept="image/*,video/*" multiple><span class="mora-system-inline-status">До 40 файлов · 250 МиБ</span></div>
    <div class="mora-image-grid visual" id="mora-vhs-grid"><div class="mora-system-empty">Выберите визуальные материалы для доски.</div></div>
    <div class="mora-system-footer-note">Видео запускается без звука. Аудиопроизводство, waveform и музыкальная библиотека остаются в VentuSample.</div>`;
  $("#mora-vhs-input", target).addEventListener("change", (event) => {
    const selected = [...event.target.files].filter((file) => file.type.startsWith("image/") || file.type.startsWith("video/")).slice(0, 40);
    const grid = $("#mora-vhs-grid", target);
    grid.replaceChildren();
    const total = selected.reduce((sum, file) => sum + file.size, 0);
    if (!selected.length) { grid.innerHTML = '<div class="mora-system-empty">Визуальные файлы не выбраны.</div>'; return; }
    if (total > 250 * 1024 * 1024) { grid.innerHTML = '<div class="mora-system-empty warning">Общий размер превышает 250 МиБ.</div>'; return; }
    selected.forEach((file) => {
      const url = URL.createObjectURL(file);
      addCleanup(() => URL.revokeObjectURL(url));
      const card = document.createElement("figure");
      card.className = "mora-image-card";
      let preview;
      if (file.type.startsWith("video/")) {
        preview = document.createElement("video");
        preview.muted = true;
        preview.playsInline = true;
        preview.controls = true;
        preview.preload = "metadata";
      } else {
        preview = document.createElement("img");
        preview.alt = file.name;
        preview.loading = "lazy";
      }
      preview.src = url;
      const caption = document.createElement("figcaption");
      caption.textContent = file.name + " · " + fileSize(file.size);
      card.append(preview, caption);
      grid.append(card);
    });
  });
}

function makeSnapshot() {
  const preferences = getPreferences();
  return {
    schema: "dak.mora.snapshot.v1",
    version: 1,
    createdAt: new Date().toISOString(),
    workspaces: getWorkspaces(),
    preferences,
    requests: readJSON(REQUEST_KEY, []).filter((id) => SYSTEM_APP_IDS.includes(id))
  };
}

function downloadJSON(name, value) {
  const blob = new Blob([JSON.stringify(value, null, 2)], { type: "application/json" });
  const url = URL.createObjectURL(blob);
  const link = document.createElement("a");
  link.href = url;
  link.download = name;
  document.body.append(link);
  link.click();
  link.remove();
  window.setTimeout(() => URL.revokeObjectURL(url), 1000);
}

function renderCloud(target) {
  target.innerHTML = `
    <div class="mora-system-toolbar"><div><span class="mora-system-kicker">BACKUP / LOCAL SNAPSHOT</span><h2>Duck Cloud</h2><p>Упакуйте пользовательские настройки в переносимый JSON-снимок.</p></div><span class="mora-system-status">PROVIDER OFFLINE</span></div>
    <div class="mora-cloud-grid">
      <article class="mora-cloud-card"><div class="mora-cloud-symbol">⇧</div><h3>Экспорт снимка</h3><p>Рабочие пространства, предпочтения Mora и очередь запросов Duck Store.</p><button class="mora-system-button" type="button" id="mora-cloud-export">Создать резервную копию</button></article>
      <article class="mora-cloud-card"><div class="mora-cloud-symbol">⇩</div><h3>Восстановление</h3><p>Проверка схемы и границ перед импортом локальных пользовательских данных.</p><label class="mora-system-button secondary" for="mora-cloud-import">Выбрать снимок</label><input id="mora-cloud-import" type="file" accept="application/json,.json"></article>
    </div>
    <div class="mora-system-notice warning"><strong>Удалённое облако не подключено</strong><span>Эта версия не синхронизирует данные с сервером и не передаёт файлы в сеть.</span></div>
    <div class="mora-system-footer-note">Максимальный размер импортируемого файла — 1 МиБ. Импорт заменяет локальные рабочие пространства, настройки и очередь запросов после подтверждения.</div>`;
  $("#mora-cloud-export", target).addEventListener("click", () => {
    downloadJSON("dak-mora-snapshot.json", makeSnapshot());
    notify("Локальный снимок подготовлен.");
  });
  $("#mora-cloud-import", target).addEventListener("change", async (event) => {
    const file = event.target.files?.[0];
    if (!file) return;
    if (file.size > 1024 * 1024) { notify("Файл превышает ограничение 1 МиБ."); return; }
    try {
      const data = JSON.parse(await file.text());
      const snapshot = validateBackupSnapshot(data);
      if (!window.confirm("Заменить текущие локальные настройки снимком от " + new Date(snapshot.createdAt).toLocaleString("ru-RU") + "?")) return;
      const ok = writeJSON(WORKSPACE_KEY, snapshot.workspaces)
        && writeJSON(PREFERENCES_KEY, snapshot.preferences)
        && writeJSON(REQUEST_KEY, snapshot.requests);
      if (ok) {
        applyPreferences(snapshot.preferences);
        notify("Локальный снимок восстановлен.");
        renderCloud(target);
      }
    } catch (error) {
      notify("Снимок отклонён: " + (error.message || "ошибка формата"));
    } finally {
      event.target.value = "";
    }
  });
}

function renderSettings(target) {
  const preferences = getPreferences();
  const typography = window.DuckTypography;
  const fontChoices = Array.isArray(typography?.choices) ? typography.choices : [];
  const currentFontId = typography?.current?.().id || "ubuntu-evo";
  const fontOptions = fontChoices.map((choice) =>
    `<option value="${choice.id}" ${choice.id === currentFontId ? "selected" : ""}>${escapeHTML(choice.family)} — ${escapeHTML(choice.description)}</option>`
  ).join("");
  target.innerHTML = `
    <div class="mora-system-toolbar"><div><span class="mora-system-kicker">APPEARANCE / ACCESSIBILITY</span><h2>Настройки Mora</h2><p>Локальные параметры оболочки и читаемости.</p></div><span class="mora-system-status">LOCAL PROFILE</span></div>
    <div class="mora-settings-list">
      <label class="mora-setting-row"><span><strong>Уменьшить движение</strong><small>Отключить необязательные переходы и анимации панелей.</small></span><input type="checkbox" id="mora-pref-motion" ${preferences.reducedMotion ? "checked" : ""}></label>
      <label class="mora-setting-row"><span><strong>Повышенный контраст</strong><small>Усилить границы, фокус и контраст вспомогательных подписей.</small></span><input type="checkbox" id="mora-pref-contrast" ${preferences.highContrast ? "checked" : ""}></label>
      <label class="mora-setting-row scale"><span><strong>Масштаб интерфейса</strong><small><output id="mora-pref-scale-value">${Math.round(preferences.scale * 100)}%</output></small></span><input type="range" id="mora-pref-scale" min="0.9" max="1.2" step="0.05" value="${preferences.scale}"></label>
      <label class="mora-setting-row typography"><span><strong>Системная гарнитура</strong><small>30 гарнитур с кириллицей; применяется к тексту оболочки.</small></span><select id="mora-pref-typography" ${fontChoices.length ? "" : "disabled"}>${fontOptions || '<option value="ubuntu-evo">Duck Ubuntu Evo — системный вариант</option>'}</select></label>
    </div>
    <div class="mora-system-actions"><button type="button" class="mora-system-button secondary" id="mora-pref-reset">Сбросить настройки</button><span class="mora-system-inline-status">Изменения сохраняются в профиле браузера.</span></div>
    <div class="mora-system-footer-note">Настройки этого экрана не меняют параметры ядра, дисплейного драйвера или системные службы.</div>`;
  const save = () => {
    const next = {
      reducedMotion: $("#mora-pref-motion", target).checked,
      highContrast: $("#mora-pref-contrast", target).checked,
      scale: Number($("#mora-pref-scale", target).value)
    };
    if (writeJSON(PREFERENCES_KEY, next)) {
      applyPreferences(next);
      $("#mora-pref-scale-value", target).textContent = Math.round(next.scale * 100) + "%";
    }
  };
  ["mora-pref-motion", "mora-pref-contrast", "mora-pref-scale"].forEach((id) => {
    $("#" + id, target).addEventListener("input", save);
    $("#" + id, target).addEventListener("change", save);
  });
  $("#mora-pref-typography", target).addEventListener("change", (event) => {
    const selected = typography?.select?.(event.target.value);
    notify(selected
      ? "Шрифт интерфейса: " + typography.current().family
      : "Каталог системных шрифтов недоступен.");
  });
  $("#mora-pref-reset", target).addEventListener("click", () => {
    const defaults = defaultPreferences();
    if (writeJSON(PREFERENCES_KEY, defaults)) {
      applyPreferences(defaults);
      renderSettings(target);
      notify("Настройки сброшены.");
    }
  });
}

function renderPorogSchool(target) {
  target.classList.add("mora-porog-content");
  const frame = document.createElement("iframe");
  frame.className = "mora-porog-frame";
  frame.title = "Порог — школа графики";
  frame.loading = "eager";
  frame.referrerPolicy = "no-referrer";
  frame.setAttribute("sandbox", "allow-scripts allow-same-origin allow-forms allow-modals");
  frame.src = "../mobile-dak/apps/porog/index.html";
  target.replaceChildren(frame);
}

function openPanel(id) {
  const app = APP_BY_ID.get(id);
  if (!app) return;
  const target = createOverlay(app);
  const renderers = {
    "dak-store": renderStore,
    "reaper-terminal": renderTerminal,
    "mora-workspaces": renderWorkspaces,
    "mora-control-center": renderControlCenter,
    expedition: renderExpedition,
    "mora-monitor": renderMonitor,
    kavun: renderKavun,
    "vhs-visual-studio": renderVisualStudio,
    "dak-cloud": renderCloud,
    setupup: renderSettings,
    "porog-school": renderPorogSchool
  };
  renderers[id](target);
}

function handleAppClick(event) {
  const trigger = event.target?.closest?.("[data-app]");
  if (!trigger) return;
  const appName = (trigger.dataset.app || "").toLocaleLowerCase("ru-RU");
  const id = APP_LOOKUP.get(appName);
  if (!id) return;
  event.preventDefault();
  event.stopPropagation();
  event.stopImmediatePropagation();
  openPanel(id);
}

function initialize() {
  applyPreferences();
  loadRegistry();
  document.addEventListener("click", handleAppClick, true);
  document.addEventListener("keydown", (event) => {
    if (event.key === "Escape" && activeOverlay) closePanel();
    if (activeOverlay && event.key === "Tab") {
      const focusable = [...activeOverlay.querySelectorAll('button:not([disabled]), input:not([disabled]), [tabindex="0"]')]
        .filter((node) => node.offsetParent !== null);
      if (!focusable.length) return;
      const first = focusable[0];
      const last = focusable[focusable.length - 1];
      if (event.shiftKey && document.activeElement === first) {
        event.preventDefault();
        last.focus();
      } else if (!event.shiftKey && document.activeElement === last) {
        event.preventDefault();
        first.focus();
      }
    }
  });
}

if (typeof document !== "undefined") initialize();
