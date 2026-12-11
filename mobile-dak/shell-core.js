(function (root, factory) {
  "use strict";
  const api = factory();
  if (typeof module === "object" && module.exports) module.exports = api;
  if (root) root.DAKAnthemCore = api;
})(typeof globalThis !== "undefined" ? globalThis : this, function () {
  "use strict";

  const STORAGE_KEY = "dak.anthem.blackline.v1";
  const SETTINGS_CONTRACT = "dak.anthem.blackline.preferences.v1";
  const MAX_STATE_BYTES = 256 * 1024;
  const MAX_WORKSPACES = 8;
  const MAX_NOTIFICATIONS = 80;
  const MAX_NOTES_CHARS = 32768;
  const APP_IDS = Object.freeze([
    "desktop", "apps", "files", "terminal", "system", "settings",
    "store", "workspaces", "notifications", "control", "editor",
    "reaper", "ventusample", "kavun", "illidia", "kabon", "gloverty", "unify"
  ]);
  const SCREEN_IDS = Object.freeze([
    "home", "apps", "files", "terminal", "system", "settings",
    "store", "workspaces", "notifications", "control", "editor", "app-detail"
  ]);

  function boundedText(value, maxLength, fallback) {
    if (typeof value !== "string") return fallback;
    return value.replace(/[\u0000-\u0008\u000B\u000C\u000E-\u001F]/g, "").trim().slice(0, maxLength);
  }

  function defaultState() {
    return {
      version: 1,
      settings: { theme: "dark", reduceMotion: false, highContrast: false, fontScale: 1, powerSaver: false },
      control: { wifiUi: true, bluetoothUi: false, airplaneUi: false, quietUi: false, brightness: 72, volume: 48 },
      workspaces: [
        { id: "development", name: "Разработка", pinned: ["terminal", "files", "reaper"] },
        { id: "media", name: "Медиа", pinned: ["ventusample", "kavun"] },
        { id: "games", name: "Игры", pinned: ["illidia", "unify"] },
        { id: "analytics", name: "Аналитика", pinned: ["system", "notifications"] }
      ],
      currentWorkspace: "development",
      appEnabled: {},
      notes: "",
      notifications: []
    };
  }

  function normaliseState(input) {
    const state = defaultState();
    if (!input || typeof input !== "object" || Array.isArray(input) || input.version !== 1) return state;

    const settings = input.settings && typeof input.settings === "object" ? input.settings : {};
    state.settings.theme = settings.theme === "light" ? "light" : "dark";
    state.settings.reduceMotion = settings.reduceMotion === true;
    state.settings.highContrast = settings.highContrast === true;
    state.settings.powerSaver = settings.powerSaver === true;
    const scale = Number(settings.fontScale);
    state.settings.fontScale = Number.isFinite(scale) ? Math.max(0.8, Math.min(1.4, scale)) : 1;

    const control = input.control && typeof input.control === "object" ? input.control : {};
    ["wifiUi", "bluetoothUi", "airplaneUi", "quietUi"].forEach((key) => {
      state.control[key] = control[key] === true;
    });
    const brightness = Number(control.brightness);
    const volume = Number(control.volume);
    state.control.brightness = Number.isFinite(brightness) ? Math.round(Math.max(10, Math.min(100, brightness))) : 72;
    state.control.volume = Number.isFinite(volume) ? Math.round(Math.max(0, Math.min(100, volume))) : 48;

    if (Array.isArray(input.workspaces) && input.workspaces.length > 0) {
      const seen = new Set();
      state.workspaces = input.workspaces.slice(0, MAX_WORKSPACES).map((item, index) => {
        const rawId = boundedText(item && item.id, 40, "workspace-" + index).toLowerCase();
        const id = /^[a-z0-9][a-z0-9_-]{0,39}$/.test(rawId) && !seen.has(rawId)
          ? rawId : "workspace-" + index;
        seen.add(id);
        const name = boundedText(item && item.name, 32, "Рабочий стол " + (index + 1)) || "Рабочий стол " + (index + 1);
        const pinned = Array.isArray(item && item.pinned)
          ? [...new Set(item.pinned.filter((app) => APP_IDS.includes(app)))].slice(0, 12)
          : [];
        return { id, name, pinned };
      });
    }
    if (!state.workspaces.some((item) => item.id === input.currentWorkspace)) {
      state.currentWorkspace = state.workspaces[0].id;
    } else {
      state.currentWorkspace = input.currentWorkspace;
    }

    if (input.appEnabled && typeof input.appEnabled === "object" && !Array.isArray(input.appEnabled)) {
      APP_IDS.forEach((id) => {
        if (typeof input.appEnabled[id] === "boolean") state.appEnabled[id] = input.appEnabled[id];
      });
    }
    state.notes = boundedText(input.notes, MAX_NOTES_CHARS, "");
    if (Array.isArray(input.notifications)) {
      state.notifications = input.notifications.slice(-MAX_NOTIFICATIONS).map((item) => ({
        id: boundedText(item && item.id, 80, "local-event"),
        title: boundedText(item && item.title, 100, "Событие"),
        detail: boundedText(item && item.detail, 240, ""),
        group: boundedText(item && item.group, 32, "DAK"),
        at: boundedText(item && item.at, 40, new Date(0).toISOString())
      }));
    }
    return state;
  }

  function loadState(storage) {
    try {
      const source = storage || (typeof localStorage !== "undefined" ? localStorage : null);
      if (!source) return defaultState();
      const raw = source.getItem(STORAGE_KEY);
      if (!raw || raw.length > MAX_STATE_BYTES) return defaultState();
      return normaliseState(JSON.parse(raw));
    } catch (_) {
      return defaultState();
    }
  }

  function saveState(storage, input) {
    const source = storage || (typeof localStorage !== "undefined" ? localStorage : null);
    if (!source) return false;
    try {
      const payload = JSON.stringify(normaliseState(input));
      if (payload.length > MAX_STATE_BYTES) return false;
      source.setItem(STORAGE_KEY, payload);
      return true;
    } catch (_) {
      return false;
    }
  }

  function validateSettingsImport(value) {
    let document = value;
    if (typeof value === "string") {
      if (value.length > 65536) throw new RangeError("IMPORT_TOO_LARGE");
      try { document = JSON.parse(value); } catch (_) { throw new TypeError("IMPORT_INVALID_JSON"); }
    }
    if (!document || typeof document !== "object" || Array.isArray(document) ||
        document.contract !== SETTINGS_CONTRACT || !document.preferences ||
        typeof document.preferences !== "object" || Array.isArray(document.preferences)) {
      throw new TypeError("IMPORT_CONTRACT_MISMATCH");
    }
    const p = document.preferences;
    if (p.theme !== "dark" && p.theme !== "light") throw new TypeError("IMPORT_THEME_INVALID");
    if (typeof p.reduceMotion !== "boolean" || typeof p.highContrast !== "boolean" ||
        typeof p.powerSaver !== "boolean") throw new TypeError("IMPORT_BOOLEAN_INVALID");
    const scale = Number(p.fontScale);
    if (!Number.isFinite(scale) || scale < 0.8 || scale > 1.4) throw new RangeError("IMPORT_SCALE_INVALID");
    return { theme: p.theme, reduceMotion: p.reduceMotion, highContrast: p.highContrast, powerSaver: p.powerSaver, fontScale: scale };
  }

  function parseTerminalCommand(line) {
    if (typeof line !== "string" || line.length > 160) throw new TypeError("COMMAND_LENGTH_INVALID");
    const value = line.trim();
    if (!value) return { command: "empty" };
    if (/[;|&$><\x60\\\n\r]/.test(value)) throw new TypeError("SHELL_SYNTAX_NOT_ALLOWED");
    const parts = value.split(/\s+/);
    const command = parts[0].toLowerCase();
    const args = parts.slice(1);
    const noArgs = ["help", "status", "apps", "time", "storage", "battery", "network", "workspace", "notifications", "clear"];
    if (noArgs.includes(command) && args.length === 0) return { command };
    if (command === "open" && args.length === 1) {
      const target = args[0].toLowerCase();
      if (SCREEN_IDS.includes(target) || APP_IDS.includes(target)) return { command, target };
      throw new TypeError("TARGET_NOT_IN_CATALOG");
    }
    throw new TypeError("COMMAND_NOT_ALLOWLISTED");
  }

  function formatBytes(value) {
    const bytes = Number(value);
    if (!Number.isFinite(bytes) || bytes < 0) return "Недоступно";
    if (bytes < 1024) return Math.round(bytes) + " Б";
    const units = ["КиБ", "МиБ", "ГиБ", "ТиБ"];
    let amount = bytes / 1024;
    let index = 0;
    while (amount >= 1024 && index < units.length - 1) { amount /= 1024; index += 1; }
    return amount.toFixed(amount >= 100 ? 0 : 1) + " " + units[index];
  }

  return Object.freeze({
    STORAGE_KEY, SETTINGS_CONTRACT, MAX_WORKSPACES, MAX_NOTIFICATIONS, MAX_NOTES_CHARS,
    APP_IDS, SCREEN_IDS, defaultState, normaliseState, loadState, saveState,
    validateSettingsImport, parseTerminalCommand, formatBytes
  });
});