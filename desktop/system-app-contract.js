export const SYSTEM_APPS = Object.freeze([
  { id: "dak-store", name: "DAK Store", aliases: ["DAK Store"], category: "Каталог", icon: "▦", description: "Каталог системных приложений и очередь запросов на подключение." },
  { id: "reaper-terminal", name: "Reaper Terminal", aliases: ["Reaper Terminal"], category: "Разработка", icon: "›_", description: "Безопасная командная палитра с ограниченным набором команд Mora." },
  { id: "mora-workspaces", name: "Рабочие пространства", aliases: ["Рабочие пространства", "Workspaces"], category: "Рабочая среда", icon: "▤", description: "Локальные профили задач и переключение контекста." },
  { id: "mora-control-center", name: "Control Center", aliases: ["Control Center"], category: "Система", icon: "◈", description: "Состояние пользовательской оболочки и доступные настройки." },
  { id: "expedition", name: "Экспедиция", aliases: ["Экспедиция", "Expedition"], category: "Файлы", icon: "▣", description: "Проводник локальных файлов с режимом только чтение." },
  { id: "mora-monitor", name: "Mora Monitor", aliases: ["Mora Monitor"], category: "Диагностика", icon: "⌁", description: "Доступные браузеру параметры устройства и экрана." },
  { id: "kavun", name: "Kavun", aliases: ["Kavun"], category: "Изображения", icon: "▧", description: "Локальная фотогалерея и просмотр изображений." },
  { id: "vhs-visual-studio", name: "VHS Visual Studio", aliases: ["VHS Visual Studio"], category: "Медиа", icon: "▨", description: "Визуальная доска изображений и видео без аудиоплеера." },
  { id: "dak-cloud", name: "DAK Cloud", aliases: ["DAK Cloud"], category: "Резервирование", icon: "☁", description: "Экспорт и восстановление локального снимка пользовательских настроек." },
  { id: "setupup", name: "Настройки", aliases: ["Настройки", "Settings"], category: "Персонализация", icon: "⚙", description: "Параметры локального интерфейса Mora." },
  { id: "porog-school", name: "Порог", aliases: ["Порог", "Школа Порог", "Porog"], category: "Творчество и обучение", icon: "П", description: "Школа графики, иллюстрации и концепт-арта с 12 модулями и локальным прогрессом." }
]);

export const SYSTEM_APP_IDS = Object.freeze(SYSTEM_APPS.map((app) => app.id));

const APP_ID_PATTERN = /^[a-z][a-z0-9-]{0,63}$/;
const PANEL_PREFIX = "desktop/system-apps.js#";

export function isSafePanelReference(id, panel) {
  return typeof id === "string"
    && APP_ID_PATTERN.test(id)
    && typeof panel === "string"
    && panel === PANEL_PREFIX + id;
}

export function validateSystemAppManifest(value) {
  if (!value || typeof value !== "object" || value.schema !== "dak.mora.system-apps.v1") {
    throw new TypeError("Unsupported Mora system-app manifest.");
  }
  if (!Array.isArray(value.apps) || value.apps.length !== SYSTEM_APPS.length) {
    throw new TypeError("The system-app manifest must contain one entry for every registered first-party panel.");
  }
  const ids = new Set();
  const rows = value.apps.map((entry) => {
    if (!entry || typeof entry !== "object"
      || typeof entry.id !== "string"
      || typeof entry.name !== "string"
      || typeof entry.category !== "string"
      || typeof entry.description !== "string"
      || !isSafePanelReference(entry.id, entry.panel)) {
      throw new TypeError("A system-app entry has an invalid identity or route.");
    }
    if (ids.has(entry.id)) throw new TypeError("Duplicate system-app identity: " + entry.id);
    ids.add(entry.id);
    return Object.freeze({ ...entry });
  });
  if (SYSTEM_APP_IDS.some((id) => !ids.has(id))) {
    throw new TypeError("The system-app manifest is missing a required app.");
  }
  return Object.freeze(rows);
}

export function parseTerminalCommand(input) {
  if (typeof input !== "string" || input.length > 240) {
    return { ok: false, message: "Команда слишком длинная или имеет неверный формат." };
  }
  const parts = input.trim().split(/\s+/).filter(Boolean);
  if (parts.length === 0) return { ok: false, message: "Введите команду. Доступно: help." };
  const [command, argument] = parts;
  if (command === "help" && parts.length === 1) {
    return { ok: true, action: "help", message: "help · status · apps · open <app-id> · clear" };
  }
  if (command === "status" && parts.length === 1) {
    return { ok: true, action: "status", message: "Mora browser shell: active · privileged operations: unavailable" };
  }
  if (command === "apps" && parts.length === 1) {
    return { ok: true, action: "apps", message: SYSTEM_APP_IDS.join(", ") };
  }
  if (command === "clear" && parts.length === 1) {
    return { ok: true, action: "clear", message: "" };
  }
  if (command === "open" && parts.length === 2 && SYSTEM_APP_IDS.includes(argument)) {
    return { ok: true, action: "open", appId: argument, message: "Открываю панель " + argument + "." };
  }
  return { ok: false, action: "reject", message: "Команда отклонена. Shell-команды и произвольное выполнение не поддерживаются." };
}

export function validateWorkspaceState(value) {
  if (!value || typeof value !== "object" || value.version !== 1
    || !Array.isArray(value.workspaces) || value.workspaces.length < 1
    || value.workspaces.length > 20 || typeof value.activeId !== "string") {
    throw new TypeError("Invalid workspace state.");
  }
  const ids = new Set();
  const workspaces = value.workspaces.map((workspace) => {
    if (!workspace || typeof workspace !== "object"
      || typeof workspace.id !== "string" || !APP_ID_PATTERN.test(workspace.id)
      || typeof workspace.name !== "string"
      || workspace.name.trim().length < 1 || workspace.name.trim().length > 48
      || typeof workspace.createdAt !== "string" || workspace.createdAt.length > 40
      || !Number.isFinite(Date.parse(workspace.createdAt))) {
      throw new TypeError("Invalid workspace entry.");
    }
    if (ids.has(workspace.id)) throw new TypeError("Duplicate workspace id.");
    ids.add(workspace.id);
    return { id: workspace.id, name: workspace.name.trim(), createdAt: workspace.createdAt };
  });
  if (!ids.has(value.activeId)) throw new TypeError("Active workspace does not exist.");
  return { version: 1, activeId: value.activeId, workspaces };
}

export function validateBackupSnapshot(value) {
  if (!value || typeof value !== "object"
    || value.schema !== "dak.mora.snapshot.v1"
    || value.version !== 1
    || typeof value.createdAt !== "string"
    || !Number.isFinite(Date.parse(value.createdAt))) {
    throw new TypeError("Unsupported DAK Cloud snapshot.");
  }
  const workspaces = validateWorkspaceState(value.workspaces);
  const preferences = value.preferences;
  if (!preferences || typeof preferences !== "object"
    || typeof preferences.reducedMotion !== "boolean"
    || typeof preferences.highContrast !== "boolean"
    || !Number.isFinite(preferences.scale)
    || preferences.scale < 0.9 || preferences.scale > 1.2) {
    throw new TypeError("Invalid snapshot preferences.");
  }
  if (!Array.isArray(value.requests) || value.requests.length > 100
    || !value.requests.every((id) => typeof id === "string" && APP_ID_PATTERN.test(id))) {
    throw new TypeError("Invalid snapshot request queue.");
  }
  return {
    schema: "dak.mora.snapshot.v1",
    version: 1,
    createdAt: value.createdAt,
    workspaces,
    preferences: {
      reducedMotion: preferences.reducedMotion,
      highContrast: preferences.highContrast,
      scale: preferences.scale
    },
    requests: [...new Set(value.requests)]
  };
}
