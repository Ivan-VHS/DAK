const STORE_PREFIX = "duck.mora.concept.";
const MAX_ROWS = 250;
const MAX_TEXT_BYTES = 128 * 1024;
const OPENABLE_APPS = new Set([
  "files", "terminal", "git", "projects", "documents", "trash",
  "disk", "downloads", "duckbridge", "kaskad-studio", "kavun",
  "kabon", "gloverty", "illidia", "unify", "po", "poi", "poi-2", "seu-beu",
  "love-il", "red-sparrow", "potreby", "mora-workspaces",
  "mora-monitor", "vhs-visual-studio", "dak-cloud",
  "mora-ai", "security", "updates", "workspace", "abriganza", "provenance",
  "desktop", "dak-store", "reaper-terminal", "expedition", "mora-control-center", "settings",
  "reaper-workbench", "pytyliki-workbench", "oplague-workbench", "ventusample-workbench"
]);

export const CONCEPT_APP_IDS = new Set([
  "files", "terminal", "git", "projects", "documents", "trash",
  "disk", "downloads", "duckbridge", "kaskad-studio",
  "kavun", "kabon", "gloverty", "illidia", "unify", "po", "poi", "poi-2",
  "seu-beu", "love-il", "red-sparrow", "potreby", "mora-workspaces",
  "mora-monitor", "vhs-visual-studio", "dak-cloud",
  "reaper-workbench", "pytyliki-workbench", "oplague-workbench", "ventusample-workbench"
]);

export const LEGACY_SUITE_MODULE_IDS = new Set([
  "mora-ai", "security", "updates", "workspace", "abriganza",
  "provenance", "desktop"
]);

const $ = (selector, root) => root.querySelector(selector);

function escapeHTML(value) {
  return String(value).replace(/[&<>"']/g, (character) => ({
    "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;", "'": "&#39;"
  })[character]);
}

function storageKey(appId) {
  return STORE_PREFIX + appId + ".v1";
}

function readState(appId, fallback) {
  try {
    const value = JSON.parse(localStorage.getItem(storageKey(appId)) || "null");
    return value === null ? fallback : value;
  } catch {
    return fallback;
  }
}

function writeState(appId, value) {
  try {
    localStorage.setItem(storageKey(appId), JSON.stringify(value));
    return true;
  } catch {
    return false;
  }
}

function heading(kicker, title, description) {
  return '<div class="duck-concept-heading"><span>' + escapeHTML(kicker) +
    '</span><h2>' + escapeHTML(title) + '</h2><p>' +
    escapeHTML(description) + '</p></div>';
}

function notice(message, tone) {
  return '<p class="duck-concept-notice ' + (tone || "neutral") + '" role="status">' +
    escapeHTML(message) + '</p>';
}

function emptyState(message) {
  return '<p class="duck-concept-empty">' + escapeHTML(message) + '</p>';
}

function localDate() {
  return new Date().toISOString().slice(0, 10);
}

function fileSize(bytes) {
  if (!Number.isFinite(bytes) || bytes < 0) return "—";
  if (bytes < 1024) return bytes + " Б";
  if (bytes < 1024 * 1024) return (bytes / 1024).toFixed(1) + " КиБ";
  return (bytes / (1024 * 1024)).toFixed(1) + " МиБ";
}

export function parseConceptCommand(input) {
  if (typeof input !== "string" || input.length > 180) {
    return { ok: false, message: "Команда слишком длинная или имеет неверный формат." };
  }
  const parts = input.trim().split(/\s+/u).filter(Boolean);
  if (parts.length === 0) return { ok: false, message: "Введите help для списка команд." };
  const command = parts[0].toLocaleLowerCase("en-US");
  if (command === "help" && parts.length === 1) {
    return { ok: true, action: "help", message: "help · status · apps · open <app-id> · clear" };
  }
  if (command === "status" && parts.length === 1) {
    return { ok: true, action: "status", message: "Mora browser session is active. Privileged host operations are unavailable." };
  }
  if (command === "apps" && parts.length === 1) {
    return { ok: true, action: "apps", message: Array.from(OPENABLE_APPS).join(", ") };
  }
  if (command === "clear" && parts.length === 1) {
    return { ok: true, action: "clear", message: "" };
  }
  if (command === "open" && parts.length === 2 && OPENABLE_APPS.has(parts[1])) {
    return { ok: true, action: "open", appId: parts[1], message: "Opening " + parts[1] + " in Mora." };
  }
  return { ok: false, message: "Команда не входит в локальный allow-list. Используйте help." };
}

function readU16(bytes, offset, littleEndian) {
  if (offset < 0 || offset + 2 > bytes.length) return null;
  return littleEndian
    ? bytes[offset] | (bytes[offset + 1] << 8)
    : (bytes[offset] << 8) | bytes[offset + 1];
}

function readU32(bytes, offset) {
  if (offset < 0 || offset + 4 > bytes.length) return null;
  return (bytes[offset] | (bytes[offset + 1] << 8) |
    (bytes[offset + 2] << 16) | (bytes[offset + 3] << 24)) >>> 0;
}

export function inspectBinaryHeader(input) {
  const bytes = input instanceof Uint8Array
    ? input
    : input instanceof ArrayBuffer ? new Uint8Array(input) : null;
  if (!bytes || bytes.length < 20) {
    return { ok: false, format: "unknown", message: "Файл слишком мал для распознавания заголовка." };
  }

  if (bytes[0] === 0x4D && bytes[1] === 0x5A) {
    if (bytes.length < 64) {
      return { ok: false, format: "PE", message: "Есть сигнатура MZ, но заголовок PE обрезан." };
    }
    const peOffset = readU32(bytes, 0x3C);
    if (peOffset === null || peOffset + 24 > bytes.length ||
        bytes[peOffset] !== 0x50 || bytes[peOffset + 1] !== 0x45 ||
        bytes[peOffset + 2] !== 0 || bytes[peOffset + 3] !== 0) {
      return { ok: false, format: "MZ", message: "MZ найден; корректная сигнатура PE не подтверждена." };
    }
    const machine = readU16(bytes, peOffset + 4, true);
    const sections = readU16(bytes, peOffset + 6, true);
    const optionalMagic = readU16(bytes, peOffset + 24, true);
    const machineName = ({ 0x014C: "x86", 0x8664: "x86_64", 0xAA64: "ARM64" })[machine] || "unknown";
    return {
      ok: true,
      format: "PE",
      machine: machineName,
      machineCode: machine,
      sections,
      optionalHeader: optionalMagic === 0x20B ? "PE32+" :
        optionalMagic === 0x10B ? "PE32" : "unknown",
      message: "Заголовок PE прочитан без запуска файла."
    };
  }

  if (bytes[0] === 0x7F && bytes[1] === 0x45 && bytes[2] === 0x4C && bytes[3] === 0x46) {
    const elfClass = bytes[4];
    const encoding = bytes[5];
    if ((elfClass !== 1 && elfClass !== 2) || (encoding !== 1 && encoding !== 2)) {
      return { ok: false, format: "ELF", message: "Некорректный класс или порядок байтов ELF." };
    }
    const littleEndian = encoding === 1;
    const machine = readU16(bytes, 18, littleEndian);
    const machineName = ({ 3: "x86", 62: "x86_64", 183: "AArch64" })[machine] || "unknown";
    return {
      ok: true,
      format: "ELF",
      class: elfClass === 2 ? "64-bit" : "32-bit",
      endian: littleEndian ? "little-endian" : "big-endian",
      machine: machineName,
      machineCode: machine,
      message: "Заголовок ELF прочитан без запуска файла."
    };
  }

  return { ok: false, format: "unknown", message: "Формат не распознан как PE или ELF." };
}

function pushToTrash(record) {
  const items = readState("trash", []);
  const safeItems = Array.isArray(items) ? items.slice(0, MAX_ROWS - 1) : [];
  safeItems.unshift({
    id: Date.now().toString(36) + Math.random().toString(36).slice(2, 8),
    deletedAt: new Date().toISOString(),
    ...record
  });
  return writeState("trash", safeItems);
}

function renderFileList(target, files, preview) {
  const list = $("[data-files-list]", target);
  const output = $("[data-files-preview]", target);
  list.replaceChildren();
  if (!files.length) {
    list.textContent = "Файлы не выбраны.";
    output.textContent = "Предпросмотр выбранного текстового файла появится здесь.";
    return;
  }
  for (const file of files) {
    const row = document.createElement("div");
    row.className = "duck-concept-row";
    const name = document.createElement("strong");
    name.textContent = file.name;
    const meta = document.createElement("span");
    meta.textContent = fileSize(file.size) + " · " + (file.type || "тип не указан");
    row.append(name, meta);
    list.append(row);
  }
  output.textContent = preview || "Содержимое не загружено. Выберите небольшой текстовый файл для локального просмотра.";
}

function renderTrash(target) {
  const items = readState("trash", []);
  const list = Array.isArray(items) ? items : [];
  const host = $("[data-trash-list]", target);
  host.replaceChildren();
  if (!list.length) {
    host.innerHTML = emptyState("Корзина пуста. Удалённые здесь записи можно восстановить до окончательной очистки.");
    return;
  }
  list.forEach((item) => {
    const row = document.createElement("article");
    row.className = "duck-concept-row duck-concept-row-actions";
    const info = document.createElement("div");
    const title = document.createElement("strong");
    title.textContent = item.title || "Без названия";
    const detail = document.createElement("span");
    detail.textContent = item.kind + " · " + new Date(item.deletedAt).toLocaleString("ru-RU");
    info.append(title, detail);
    const restore = document.createElement("button");
    restore.type = "button";
    restore.dataset.restoreTrash = item.id;
    restore.textContent = "Восстановить";
    const remove = document.createElement("button");
    remove.type = "button";
    remove.dataset.removeTrash = item.id;
    remove.className = "secondary";
    remove.textContent = "Удалить навсегда";
    row.append(info, restore, remove);
    host.append(row);
  });
}

function defaultWorkspaces() {
  const createdAt = new Date().toISOString();
  return { version: 1, activeId: "ws-main", workspaces: [
    { id: "ws-main", name: "Основное", createdAt }
  ] };
}

const BACKUP_ARRAY_KEYS = new Set([
  "projects", "trash", "kabon", "gloverty", "illidia", "unify", "po",
  "poi", "poi-2", "love-il"
]);
const BACKUP_OBJECT_KEYS = new Set([
  "documents", "seu-beu", "red-sparrow", "mora-workspaces"
]);
const BACKUP_ALLOWED_KEYS = new Set([...BACKUP_ARRAY_KEYS, ...BACKUP_OBJECT_KEYS]);
const MAX_BACKUP_BYTES = 4 * 1024 * 1024;

export function validateWorkspaceSnapshot(value) {
  if (!value || typeof value !== "object" || Array.isArray(value) ||
      value.schema !== "duck.mora.workspace-export.v1" ||
      !value.data || typeof value.data !== "object" || Array.isArray(value.data)) {
    return { ok: false, message: "Неверная схема резервной копии Duck Suite." };
  }

  const keys = Object.keys(value.data);
  if (keys.length === 0 || keys.some((key) => !BACKUP_ALLOWED_KEYS.has(key))) {
    return { ok: false, message: "Снимок содержит неизвестные или отсутствующие разделы." };
  }

  for (const key of keys) {
    const item = value.data[key];
    if (BACKUP_ARRAY_KEYS.has(key)) {
      if (!Array.isArray(item) || item.length > MAX_ROWS ||
          item.some((entry) => !entry || typeof entry !== "object" || Array.isArray(entry))) {
        return { ok: false, message: "Повреждён список: " + key + "." };
      }
    } else if (!item || typeof item !== "object" || Array.isArray(item)) {
      return { ok: false, message: "Повреждён объект раздела: " + key + "." };
    }

    if (key === "mora-workspaces") {
      const spaces = Array.isArray(item.workspaces) ? item.workspaces : [];
      const ids = new Set();
      const validSpaces = spaces.every((space) => {
        if (!space || typeof space.id !== "string" ||
            !/^[a-z0-9-]{3,64}$/u.test(space.id) ||
            typeof space.name !== "string" || !space.name.trim() ||
            space.name.length > 48 ||
            typeof space.createdAt !== "string" ||
            !Number.isFinite(Date.parse(space.createdAt)) ||
            ids.has(space.id)) return false;
        ids.add(space.id);
        return true;
      });
      if (item.version !== 1 || !Array.isArray(item.workspaces) ||
          spaces.length < 1 || spaces.length > 20 || !validSpaces ||
          !spaces.some((space) => space.id === item.activeId)) {
        return { ok: false, message: "Повреждён список рабочих пространств." };
      }
    }
    if (key === "documents" && typeof item.body !== "string") {
      return { ok: false, message: "Содержимое документа должно быть текстом." };
    }
    if (key === "red-sparrow" && typeof item.text !== "string") {
      return { ok: false, message: "Творческие заметки должны быть текстом." };
    }
  }

  return { ok: true, data: value.data };
}

export function applyWorkspaceSnapshot(value) {
  const validation = validateWorkspaceSnapshot(value);
  if (!validation.ok) return validation;

  const keys = Object.keys(validation.data);
  const previous = new Map();
  try {
    for (const id of keys) previous.set(id, localStorage.getItem(storageKey(id)));
    for (const id of keys) {
      localStorage.setItem(storageKey(id), JSON.stringify(validation.data[id]));
    }
    return { ok: true, message: keys.length + " разделов восстановлено из резервной копии." };
  } catch {
    for (const [id, raw] of previous) {
      try {
        if (raw === null) localStorage.removeItem(storageKey(id));
        else localStorage.setItem(storageKey(id), raw);
      } catch {}
    }
    return { ok: false, message: "Хранилище отказало при импорте. Предыдущие данные восстановлены." };
  }
}

function createSnapshot() {
  const keys = [
    "projects", "documents", "trash", "kabon", "gloverty", "illidia", "unify",
    "po", "poi", "poi-2", "love-il", "seu-beu", "red-sparrow", "mora-workspaces"
  ];
  const data = {};
  for (const id of keys) {
    data[id] = readState(id, id === "documents" ? { title: "Новая заметка", body: "" } :
      id === "red-sparrow" ? { text: "" } :
      id === "seu-beu" ? {} :
      id === "mora-workspaces" ? defaultWorkspaces() : []);
  }
  return {
    schema: "duck.mora.workspace-export.v1",
    exportedAt: new Date().toISOString(),
    data
  };
}

export function mountConceptAppPanel(appId, target, options = {}) {
  if (!CONCEPT_APP_IDS.has(appId) || !target) return null;
  const openApp = typeof options.openApp === "function" ? options.openApp : () => {};
  const notify = typeof options.notify === "function" ? options.notify : () => {};
  const objectUrls = new Set();
  let selectedFiles = [];

  if (appId === "files") {
    target.innerHTML = heading("FILES / LOCAL PICKER", "Файловый менеджер",
      "Выберите файлы вручную. Браузер не получает доступ ко всему диску и не изменяет оригиналы.") +
      '<div class="duck-concept-toolbar"><label class="duck-concept-button">Выбрать файлы<input data-files-input type="file" multiple hidden></label><button type="button" data-action="clear-files" class="secondary">Очистить выбор</button></div>' +
      '<div class="duck-concept-columns"><section><h3>Выбранные файлы</h3><div data-files-list></div></section><section><h3>Текстовый предпросмотр</h3><pre data-files-preview></pre></section></div>' +
      notice("Доступ ограничен только теми файлами, которые выбрал пользователь.", "neutral");
    renderFileList(target, [], "");
  } else if (appId === "terminal") {
    target.innerHTML = heading("MORA / SAFE COMMANDS", "Терминал Duck",
      "Командная палитра управляет только окнами и локальным интерфейсом Mora. Shell и произвольное выполнение отключены.") +
      '<div class="duck-terminal"><div data-terminal-output class="duck-terminal-output">Duck Terminal · browser session\nВведите help для списка безопасных команд.</div><form data-terminal-form><label for="duck-terminal-input">mora $</label><input id="duck-terminal-input" data-terminal-input maxlength="180" autocomplete="off" spellcheck="false" required><button type="submit">Выполнить</button></form></div>' +
      notice("Нет доступа к Bash, PowerShell, cmd.exe, процессам, системным файлам или ядру.", "warning");
  } else if (appId === "git") {
    const repos = [
      ["DAK", "Система и Mora", "https://github.com/Ivan-VHS/DAK"],
      ["Kaskad", "Математика и K3", "https://github.com/Ivan-VHS/Kaskad"],
      ["Reaper", "Язык и toolchain", "https://github.com/Ivan-VHS/Reaper"],
      ["Pytyliki", "Нативные вычисления", "https://github.com/Ivan-VHS/Pytyliki"],
      ["VentuSample", "Аудио и DSP", "https://github.com/Ivan-VHS/VentuSample"],
      ["OPlague", "Инспекция устройств", "https://github.com/Ivan-VHS/OPlague"]
    ];
    target.innerHTML = heading("GIT / PROJECT LINKS", "Git и проекты",
      "Быстрый доступ к репозиториям и командам. Эта панель не хранит токены и не выполняет git-команды.") +
      '<div class="duck-concept-list" data-git-list></div>' +
      notice("Для клонирования используйте установленный Git в доверенном терминале. Удалённая авторизация здесь не подключена.", "neutral");
    const list = $("[data-git-list]", target);
    repos.forEach(([name, description, url]) => {
      const row = document.createElement("article");
      row.className = "duck-concept-row duck-concept-row-actions";
      const copy = document.createElement("div");
      const title = document.createElement("strong");
      title.textContent = name;
      const detail = document.createElement("span");
      detail.textContent = description;
      copy.append(title, detail);
      const open = document.createElement("a");
      open.href = url;
      open.target = "_blank";
      open.rel = "noopener noreferrer";
      open.textContent = "GitHub ↗";
      const clone = document.createElement("button");
      clone.type = "button";
      clone.dataset.copyClone = "git clone " + url + ".git";
      clone.textContent = "Копировать clone";
      row.append(copy, open, clone);
      list.append(row);
    });
  } else if (appId === "projects") {
    target.innerHTML = heading("PROJECTS / LOCAL BOARD", "Проекты",
      "Локальная доска проектов Mora. Записи сохраняются в профиле браузера.") +
      '<form data-project-form class="duck-concept-form"><label>Название проекта<input name="title" maxlength="80" required></label><label>Краткое описание<input name="description" maxlength="180"></label><button type="submit">Добавить проект</button></form>' +
      '<div data-project-list class="duck-concept-list"></div>';
    renderProjectList(target);
  } else if (appId === "documents") {
    const documentState = readState("documents", { title: "Новая заметка", body: "" });
    const doc = documentState && typeof documentState === "object" ? documentState : { title: "Новая заметка", body: "" };
    target.innerHTML = heading("DOCUMENTS / MARKDOWN", "Документы",
      "Локальный Markdown-блокнот с сохранением и экспортом. Файлы не отправляются в сеть.") +
      '<label class="duck-concept-label">Название<input data-doc-title maxlength="100"></label>' +
      '<label class="duck-concept-label">Содержание<textarea data-doc-body rows="12" maxlength="50000" spellcheck="true"></textarea></label>' +
      '<div class="duck-concept-toolbar"><button type="button" data-action="save-doc">Сохранить</button><button type="button" data-action="export-doc" class="secondary">Экспорт .md</button><button type="button" data-action="trash-doc" class="danger">В корзину</button></div>' +
      '<p data-doc-status class="duck-concept-status">Локальная заметка.</p>';
    $("[data-doc-title]", target).value = String(doc.title || "Новая заметка");
    $("[data-doc-body]", target).value = String(doc.body || "");
  } else if (appId === "trash") {
    target.innerHTML = heading("TRASH / RECOVERY", "Корзина",
      "Здесь находятся только записи, удалённые из локальных модулей Mora. Удаление файлов ОС не выполняется.") +
      '<div data-trash-list class="duck-concept-list"></div><button type="button" data-action="empty-trash" class="secondary">Очистить корзину</button>';
    renderTrash(target);
  } else if (appId === "disk") {
    target.innerHTML = heading("STORAGE / ORIGIN QUOTA", "Хранилище",
      "Показывает только квоту хранилища текущего сайта, не свободное место физических дисков.") +
      '<div class="duck-concept-metrics" data-disk-metrics></div><div class="duck-concept-toolbar"><button type="button" data-action="refresh-disk">Обновить</button><button type="button" data-action="persist-storage" class="secondary">Запросить постоянное хранение</button></div><p data-disk-status class="duck-concept-status" role="status">Читаю доступную оценку браузера…</p>';
    refreshDisk(target);
  } else if (appId === "downloads") {
    target.innerHTML = heading("DOWNLOADS / EXPORT", "Экспорт и загрузки",
      "Создайте резервный JSON-снимок локальных данных приложений. Браузер не может просматривать системную папку Downloads.") +
      '<div class="duck-concept-panel"><strong>Снимок рабочего пространства</strong><p>В архив включаются проекты, заметки, корзина, локальные расходы, библиотека игр и ручной реестр устройств.</p><button type="button" data-action="export-workspace">Скачать JSON-снимок</button></div><p data-download-status class="duck-concept-status" role="status"></p>';
  } else if (appId === "duckbridge") {
    target.innerHTML = heading("DUCKBRIDGE / READ-ONLY INSPECTOR", "DuckBridge",
      "Инспекция заголовков PE и ELF выбранного файла без загрузки DLL, запуска процесса или изменения файла.") +
      '<label class="duck-concept-button">Выбрать EXE / DLL / ELF<input data-bridge-file type="file" accept=".exe,.dll,.elf,.so" hidden></label><pre data-bridge-report class="duck-concept-output">Файл не выбран.</pre>' +
      notice("Запуск Windows-приложений требует нативного процесса, Win32 API compatibility runtime и графического backend. Браузер их не подменяет.", "warning");
  } else if (appId === "kaskad-studio") {
    target.innerHTML = heading("KASKAD / MATHEMATICAL RESEARCH", "Kaskad Mat Studio",
      "Нативная математическая среда: точная арифметика K3, исследовательские записи, Reaper source, CSV evidence и графики.") +
      '<div class="duck-concept-metrics"><article><span>K3 radix</span><strong>1000</strong><small>Канонические позиционные группы</small></article><article><span>Native</span><strong>C11</strong><small>Точное целочисленное ядро</small></article><article><span>Evidence</span><strong>Separate</strong><small>Вычисление не равно доказательству</small></article></div>' +
      '<div class="duck-concept-panel"><strong>Пример точного вычисления</strong><pre>1k + 1 = 1k1</pre><p>Калькулятор K3 встроен в нативную сборку Studio. Браузерная оболочка здесь служит безопасной точкой запуска и документации.</p><a href="https://github.com/Ivan-VHS/Kaskad" target="_blank" rel="noopener noreferrer">Открыть исходники Kaskad ↗</a></div>' +
      '<div class="duck-concept-command"><code>cmake -S native/studio -B build/studio</code><button type="button" data-copy-text="cmake -S native/studio -B build/studio">Копировать</button></div>' +
      '<div class="duck-concept-command"><code>cmake --build build/studio --parallel</code><button type="button" data-copy-text="cmake --build build/studio --parallel">Копировать</button></div>' +
      '<div class="duck-concept-command"><code>ctest --test-dir build/studio --output-on-failure</code><button type="button" data-copy-text="ctest --test-dir build/studio --output-on-failure">Копировать</button></div>' +
      notice("Не выдаём браузерный макет за нативную среду и не меняем статусы математических утверждений.", "neutral");
  } else if (appId === "mora-workspaces") {
    target.innerHTML = heading("MORA / WORKSPACE PROFILES", "Рабочие пространства",
      "Именованные профили для контекста работы. Переключение меняет локальный активный профиль Mora, но не изолирует процессы и файлы ОС.") +
      '<div class="duck-concept-panel"><span class="duck-concept-status-label">АКТИВНОЕ ПРОСТРАНСТВО</span><strong data-workspace-current>Основное</strong><p>Список хранится в текущем профиле браузера.</p></div>' +
      '<form data-workspace-form class="duck-concept-form"><label>Название профиля<input name="name" maxlength="48" required placeholder="Например, Разработка"></label><button type="submit">Создать пространство</button></form><div data-workspace-list class="duck-concept-list"></div>' +
      notice("Профили не создают отдельные системные учётные записи и не дают доступа к процессам или папкам ОС.", "warning");
    renderWorkspaces(target);
  } else if (appId === "mora-monitor") {
    target.innerHTML = heading("MORA MONITOR / BROWSER TELEMETRY", "Mora Monitor",
      "Только показатели, которые текущий браузер реально предоставляет странице. Не выдаём приблизительную оценку за датчики CPU, GPU, температуру или физическую память.") +
      '<div class="duck-concept-toolbar"><button type="button" data-action="refresh-host">Обновить показатели</button></div><div data-host-metrics class="duck-concept-metrics"></div><p data-host-metrics-status class="duck-concept-status">Доступность отдельных полей зависит от браузера и политики приватности.</p>' +
      notice("Нет доступа к температуре CPU/GPU, SMART дисков, PCI, драйверам и системным счётчикам.", "warning");
    renderHostMetrics(target);
  } else if (appId === "vhs-visual-studio") {
    target.innerHTML = heading("VHS VISUAL STUDIO / LOCAL MEDIA BOARD", "VHS Visual Studio",
      "Локальная доска изображений и беззвучного предпросмотра видео. Аудиопроигрыватель и звуковые модули остаются в VentuSample.") +
      '<div class="duck-concept-toolbar"><label class="duck-concept-button">Добавить изображения и видео<input data-vhs-files type="file" accept="image/*,video/*" multiple hidden></label><span class="duck-concept-status">Видео открывается только в muted preview.</span></div><div data-vhs-grid class="duck-concept-gallery"></div>' +
      notice("Оригиналы не загружаются в сеть; предпросмотр работает только пока окно открыто. Видео принудительно muted.", "neutral");
  } else if (appId === "dak-cloud") {
    target.innerHTML = heading("DUCK CLOUD / LOCAL BACKUP", "Duck Cloud",
      "Резервный JSON-снимок данных Duck Suite. Это экспорт/импорт профиля браузера, а не удалённая синхронизация или облачный сервер.") +
      '<div class="duck-concept-panel"><strong>Резервная копия профиля</strong><p>В снимок входят проекты, заметки, локальный журнал расходов, библиотека игр, устройства, маршруты, творческие записи и рабочие профили.</p><div class="duck-concept-toolbar"><button type="button" data-action="export-cloud">Экспортировать снимок</button><label class="duck-concept-button">Импортировать JSON<input data-cloud-import type="file" accept="application/json,.json" hidden></label></div><p data-cloud-status class="duck-concept-status" role="status">Импорт сначала проверяет схему и размер файла. При ошибке текущие данные сохраняются.</p></div>' +
      notice("Нет удалённого аккаунта и автоматической синхронизации. Файл резервной копии хранится там, куда его сохранит пользователь.", "warning");
  } else if (appId === "potreby") {
    target.innerHTML = heading("POTREBY / FIGHTING GAME", "Potreby",
      "Отдельный игровой раздел Duck: тактический бой, оригинальные арены и музыкальные темы внутри игры. Здесь показан встроенный visual showcase, а не симуляция матча.") +
      '<div class="duck-potreby-metrics"><article><span>RECOVERED NATIVE HOST</span><strong>0.2.0</strong><small>Linux / X11 · Qt 6 host documented</small></article><article><span>VISUAL SHOWCASE</span><strong>V2</strong><small>Neo Arcade · stage and fighter concepts</small></article><article><span>COMBAT AUTHORITY</span><strong>DAK</strong><small>Deterministic C17/C++ combat core</small></article></div>' +
      '<div class="duck-potreby-frame"><iframe title="Potreby — Neo Arcade visual showcase" src="../apps/potreby/preview/index.html" loading="lazy" referrerpolicy="same-origin"></iframe></div>' +
      '<div class="duck-concept-panel"><strong>Нативная игровая сборка</strong><p>Проект <code>projects/potreby</code> содержит recovered native host для Linux/X11. Он собирается отдельно; браузерная Mora не запускает исполняемые файлы и не подменяет нативный игровой процесс.</p>' +
      '<div class="duck-concept-command"><code>cmake -S . -B build/potreby -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON -DDAK_BUILD_NATIVE=OFF -DPOTREBY_BUILD_NATIVE=ON</code><button type="button" data-copy-text="cmake -S . -B build/potreby -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON -DDAK_BUILD_NATIVE=OFF -DPOTREBY_BUILD_NATIVE=ON">Копировать</button></div>' +
      '<div class="duck-concept-command"><code>cmake --build build/potreby --target potreby_native --parallel</code><button type="button" data-copy-text="cmake --build build/potreby --target potreby_native --parallel">Копировать</button></div>' +
      '<div class="duck-concept-toolbar"><a class="duck-concept-link" href="https://github.com/Ivan-VHS/DAK/tree/main/projects/potreby" target="_blank" rel="noopener noreferrer">Исходники игры ↗</a><a class="duck-concept-link secondary" href="https://github.com/Ivan-VHS/DAK/tree/main/apps/potreby" target="_blank" rel="noopener noreferrer">Visual profile ↗</a></div></div>' +
      notice("Showcase не запускает бой и не воспроизводит игровой рендерер. Нативный host, production sprite atlases и отдельная проверка аудио/ввода остаются реальными границами сборки.", "warning");
  } else if (appId === "reaper-workbench" || appId === "pytyliki-workbench" ||
             appId === "oplague-workbench" || appId === "ventusample-workbench") {
    const workbenches = {
      "reaper-workbench": {
        title: "Reaper",
        area: "Language & Native Toolchain",
        detail: "Язык Reaper и user-space toolchain. Панель открывает документацию и репозиторий, не запускает команды автоматически.",
        repository: "https://github.com/Ivan-VHS/Reaper",
        docs: "https://github.com/Ivan-VHS/Reaper/blob/main/README.md",
        boundary: "Нативные и reference runtime-пути остаются раздельными. Никакого скрытого запуска или shell-доступа."
      },
      "pytyliki-workbench": {
        title: "Pytyliki",
        area: "Computing & Diagnostics",
        detail: "Инструменты вычислений, профили диагностики и нативная CLI/Win32 инфраструктура.",
        repository: "https://github.com/Ivan-VHS/Pytyliki",
        docs: "https://github.com/Ivan-VHS/Pytyliki/blob/main/README.md",
        boundary: "Диагностические операции запускаются только в нативной среде с явными ограничениями."
      },
      "oplague-workbench": {
        title: "OPlague",
        area: "Hardware Evidence",
        detail: "Инвентаризация устройств, проверяемые измерения и обратимые профили производительности.",
        repository: "https://github.com/Ivan-VHS/OPlague",
        docs: "https://github.com/Ivan-VHS/OPlague/blob/main/README.md",
        boundary: "Браузер не получает доступ к драйверам, PCI, реестру или системному плану питания."
      },
      "ventusample-workbench": {
        title: "VentuSample",
        area: "Audio & DSP",
        detail: "Единственная точка аудиоинструментов в экосистеме Duck: sample design, DSP и работа со звуковыми наборами.",
        repository: "https://github.com/Ivan-VHS/VentuSample",
        docs: "https://github.com/Ivan-VHS/VentuSample/blob/main/README.md",
        boundary: "Аудиомодули не дублируются в других приложениях. Реальные аудиопроцессы остаются в нативной сборке VentuSample."
      }
    };
    const workbench = workbenches[appId];
    target.innerHTML = heading(workbench.area, workbench.title, workbench.detail) +
      '<div class="duck-concept-panel"><strong>Проект</strong><p>' + escapeHTML(workbench.boundary) + '</p>' +
      '<div class="duck-concept-toolbar"><a class="duck-concept-link" href="' + workbench.repository + '" target="_blank" rel="noopener noreferrer">Репозиторий ↗</a>' +
      '<a class="duck-concept-link secondary" href="' + workbench.docs + '" target="_blank" rel="noopener noreferrer">Документация ↗</a></div></div>' +
      notice("Команды показываются как справка. Автоматический запуск и привилегированные операции отключены.", "neutral");
  } else if (appId === "kavun") {
    target.innerHTML = heading("KAVUN / LOCAL PHOTO GALLERY", "Kavun",
      "Выберите изображения для локальной галереи. Оригиналы остаются на устройстве и не отправляются на сервер.") +
      '<label class="duck-concept-button">Добавить фотографии<input data-kavun-files type="file" accept="image/*" multiple hidden></label><div data-kavun-grid class="duck-concept-gallery"></div><p data-kavun-status class="duck-concept-status">Пока нет выбранных фотографий.</p>';
  } else if (appId === "kabon") {
    target.innerHTML = heading("KA-BON / PERSONAL BUDGET", "Ka-bon",
      "Личный бюджет с ручным вводом. Здесь нет фиктивных банковских подключений и придуманных расходов.") +
      '<form data-expense-form class="duck-concept-form"><label>Сумма<input name="amount" type="number" min="0.01" max="100000000" step="0.01" required></label><label>Категория<input name="category" maxlength="48" placeholder="Продукты, транспорт…" required></label><label>Дата<input name="date" type="date" required></label><button type="submit">Добавить расход</button></form><div data-expense-summary class="duck-concept-metrics"></div><div data-expense-list class="duck-concept-list"></div>';
    $("[name=date]", target).value = localDate();
    renderExpenses(target);
  } else if (appId === "gloverty") {
    target.innerHTML = heading("GLOVERTY / LOCAL SCENES", "Gloverty",
      "Сценарии интерфейса Mora. Переключатели сохраняют локальный профиль и не управляют физическими устройствами.") +
      '<div class="duck-concept-list" data-scene-list></div><p data-scene-status class="duck-concept-status">Сценарии управляют только предпочтениями оболочки.</p>';
    renderScenes(target);
  } else if (appId === "illidia") {
    target.innerHTML = heading("ILLIDIA / GAME LIBRARY", "Illidia",
      "Локальная библиотека игр. Регистрация и ссылки работают; запуск EXE и управление игровыми процессами остаются задачей нативного DuckBridge.") +
      '<form data-game-form class="duck-concept-form"><label>Название игры<input name="title" maxlength="80" required></label><label>Магазин / источник<input name="store" maxlength="48" placeholder="Steam, GOG, Epic…"></label><label>Официальная ссылка<input name="url" type="url" maxlength="300" placeholder="https://…"></label><button type="submit">Добавить игру</button></form><div data-game-list class="duck-concept-list"></div>';
    renderGames(target);
  } else if (appId === "unify") {
    target.innerHTML = heading("UNIFY / DEVICE REGISTER", "Unify",
      "Ручной реестр устройств. Сканирование Bluetooth, USB, драйверов и подключение устройств требуют нативного системного сервиса.") +
      '<form data-device-form class="duck-concept-form"><label>Устройство<input name="name" maxlength="80" required></label><label>Тип<input name="kind" maxlength="40" placeholder="Дисплей, контроллер…"></label><button type="submit">Добавить в реестр</button></form><div data-device-list class="duck-concept-list"></div>' +
      notice("Состояние устройств вводится вручную и не является телеметрией в реальном времени.", "warning");
    renderDevices(target);
  } else if (appId === "po") {
    target.innerHTML = heading("PO / ROUTE NOTES", "Po — маршруты и точки",
      "Собирайте локальные точки и заметки маршрута. Реальная навигация требует отдельного геосервиса.") +
      '<form data-waypoint-form class="duck-concept-form"><label>Название точки<input name="name" maxlength="80" required></label><label>Адрес или ориентир<input name="place" maxlength="160"></label><label>Заметка<input name="note" maxlength="180"></label><button type="submit">Добавить точку</button></form><div data-waypoint-list class="duck-concept-list"></div>' +
      notice("Геолокация не запрашивается автоматически; записи вводятся вручную.", "neutral");
    renderWaypoints(target);
  } else if (appId === "poi" || appId === "poi-2" || appId === "love-il") {
    const contentId = appId;
    const labels = {
      poi: ["POI / QUICK CAPTURE", "Быстрые заметки", "Короткие мысли и записи в одном локальном списке.", "Добавить заметку"],
      "poi-2": ["POI-2 / KNOWLEDGE BASE", "База знаний", "Собирайте справки, выдержки и ссылки в локальную базу.", "Добавить карточку"],
      "love-il": ["LOVE-IL / PRIVATE JOURNAL", "Личный дневник", "Личные записи хранятся локально в профиле текущего браузера.", "Сохранить запись"]
    };
    const [kicker,title,description,action] = labels[contentId];
    target.innerHTML = heading(kicker, title, description) +
      '<form data-note-form class="duck-concept-form"><label>Заголовок<input name="title" maxlength="100" required></label><label>Текст<textarea name="body" rows="4" maxlength="4000" required></textarea></label><button type="submit">' + action + '</button></form><div data-note-list data-note-app="' + contentId + '" class="duck-concept-list"></div>';
    renderNoteEntries(target, contentId);
  } else if (appId === "seu-beu") {
    target.innerHTML = heading("SEU-BEU / SHARE REVIEW", "Проверка перед обменом",
      "Контрольный список перед передачей файлов. Он помогает не забыть шаги, но не является шифрованием или DLP.") +
      '<div class="duck-concept-list" data-share-checks></div><p data-share-status class="duck-concept-status" role="status">Отметьте выполненные проверки.</p>';
    renderShareChecklist(target);
  } else if (appId === "red-sparrow") {
    const saved = readState("red-sparrow", { text: "" });
    target.innerHTML = heading("RED SPARROW / CREATIVE WORKSHOP", "赤雀 · Red Sparrow",
      "Творческая лаборатория персонажей, сцен, визуальных концепций и безопасной экранной постановки.") +
      '<label class="duck-concept-label">Творческие заметки<textarea data-sparrow-note rows="12" maxlength="12000" spellcheck="true"></textarea></label><div class="duck-concept-toolbar"><button type="button" data-action="save-sparrow">Сохранить</button><button type="button" class="secondary" data-action="export-sparrow">Экспорт .md</button></div><p data-sparrow-status class="duck-concept-status">Заметки остаются в локальном профиле.</p>';
    $("[data-sparrow-note]", target).value = String(saved.text || "");
  }

  const handleSubmit = (event) => {
    const form = event.target;
    event.preventDefault();
    if (form.matches("[data-terminal-form]")) {
      const input = $("[data-terminal-input]", form);
      const output = $("[data-terminal-output]", target);
      const command = input.value;
      input.value = "";
      const result = parseConceptCommand(command);
      if (result.action === "clear") { output.textContent = ""; return; }
      output.textContent += "\n\nmora $ " + command + "\n" + result.message;
      if (result.ok && result.action === "open") openApp(result.appId);
      return;
    }
    if (form.matches("[data-project-form]")) {
      const data = new FormData(form);
      const items = readState("projects", []);
      const list = Array.isArray(items) ? items.slice(0, MAX_ROWS - 1) : [];
      list.unshift({ id: Date.now().toString(36), title: String(data.get("title")).trim(), description: String(data.get("description") || "").trim(), createdAt: new Date().toISOString() });
      if (writeState("projects", list)) { form.reset(); renderProjectList(target); notify("Проект сохранён локально."); }
      else notify("Не удалось сохранить проект: хранилище недоступно.");
      return;
    }
    if (form.matches("[data-expense-form]")) {
      const data = new FormData(form);
      const amount = Number(data.get("amount"));
      const category = String(data.get("category") || "").trim();
      const date = String(data.get("date") || "");
      if (!Number.isFinite(amount) || amount <= 0 || amount > 100000000 || !category || !/^\d{4}-\d{2}-\d{2}$/u.test(date)) {
        notify("Проверьте сумму, категорию и дату.");
        return;
      }
      const items = readState("kabon", []);
      const list = Array.isArray(items) ? items.slice(0, MAX_ROWS - 1) : [];
      list.unshift({ id: Date.now().toString(36), amount: Math.round(amount * 100) / 100, category, date });
      if (writeState("kabon", list)) { form.reset(); $("[name=date]", target).value = localDate(); renderExpenses(target); notify("Расход сохранён локально."); }
      return;
    }
    if (form.matches("[data-game-form]")) {
      const data = new FormData(form);
      const title = String(data.get("title") || "").trim();
      const store = String(data.get("store") || "").trim();
      const url = String(data.get("url") || "").trim();
      if (!title || (url && !/^https:\/\//iu.test(url))) { notify("Название обязательно; ссылка должна использовать HTTPS."); return; }
      const items = readState("illidia", []);
      const list = Array.isArray(items) ? items.slice(0, MAX_ROWS - 1) : [];
      list.unshift({ id: Date.now().toString(36), title, store, url, addedAt: new Date().toISOString() });
      if (writeState("illidia", list)) { form.reset(); renderGames(target); notify("Игра добавлена в локальную библиотеку."); }
      return;
    }
    if (form.matches("[data-device-form]")) {
      const data = new FormData(form);
      const name = String(data.get("name") || "").trim();
      const kind = String(data.get("kind") || "").trim();
      if (!name) return;
      const items = readState("unify", []);
      const list = Array.isArray(items) ? items.slice(0, MAX_ROWS - 1) : [];
      list.unshift({ id: Date.now().toString(36), name, kind, addedAt: new Date().toISOString() });
      if (writeState("unify", list)) { form.reset(); renderDevices(target); notify("Устройство добавлено вручную."); }
      return;
    }
    if (form.matches("[data-waypoint-form]")) {
      const data = new FormData(form);
      const name = String(data.get("name") || "").trim();
      if (!name) return;
      const entries = readState("po", []);
      const list = Array.isArray(entries) ? entries.slice(0, MAX_ROWS - 1) : [];
      list.push({ id: Date.now().toString(36), name, place: String(data.get("place") || "").trim(), note: String(data.get("note") || "").trim() });
      if (writeState("po", list)) { form.reset(); renderWaypoints(target); notify("Точка маршрута сохранена."); }
      return;
    }
    if (form.matches("[data-note-form]")) {
      const data = new FormData(form);
      const appId = $("[data-note-list]", target)?.dataset.noteApp;
      const title = String(data.get("title") || "").trim();
      const body = String(data.get("body") || "").trim();
      if (!appId || !title || !body) return;
      const entries = readState(appId, []);
      const list = Array.isArray(entries) ? entries.slice(0, MAX_ROWS - 1) : [];
      list.unshift({ id: Date.now().toString(36), title, body, createdAt: new Date().toISOString() });
      if (writeState(appId, list)) { form.reset(); renderNoteEntries(target, appId); notify("Запись сохранена локально."); }
      return;
    }
    if (form.matches("[data-workspace-form]")) {
      const name = String(new FormData(form).get("name") || "").trim();
      if (!name) return;
      const state = readWorkspaceState();
      if (state.workspaces.length >= 20) {
        notify("Достигнут предел в 20 рабочих пространств.");
        return;
      }
      if (state.workspaces.some((space) => space.name.toLocaleLowerCase("ru-RU") === name.toLocaleLowerCase("ru-RU"))) {
        notify("Пространство с таким названием уже существует.");
        return;
      }
      const id = "ws-" + Date.now().toString(36);
      state.workspaces.push({ id, name: name.slice(0, 48), createdAt: new Date().toISOString() });
      state.activeId = id;
      if (writeState("mora-workspaces", state)) {
        form.reset();
        renderWorkspaces(target);
        notify("Рабочее пространство создано.");
      } else {
        notify("Не удалось сохранить рабочее пространство.");
      }
    }
  };

  const handleClick = (event) => {
    const button = event.target.closest("button");
    if (!button) return;
    if (button.dataset.vhsToggle) {
      const video = Array.from(target.querySelectorAll("video[data-vhs-id]"))
        .find((item) => item.dataset.vhsId === button.dataset.vhsToggle);
      if (video) {
        video.muted = true;
        video.defaultMuted = true;
        video.volume = 0;
        if (video.paused) {
          video.play().then(() => {
            button.textContent = "Остановить";
          }).catch(() => {
            notify("Браузер не разрешил воспроизвести выбранное видео.");
          });
        } else {
          video.pause();
          button.textContent = "Просмотреть без звука";
        }
      }
      return;
    }
    if (button.dataset.action === "clear-files") {
      selectedFiles = [];
      renderFileList(target, [], "");
    } else if (button.dataset.action === "refresh-host") {
      renderHostMetrics(target);
    } else if (button.dataset.action === "export-cloud") {
      downloadBlob(JSON.stringify(createSnapshot(), null, 2),
        "duck-suite-backup-" + localDate() + ".json", "application/json;charset=utf-8");
      const status = $("[data-cloud-status]", target);
      if (status) status.textContent = "Локальная резервная копия подготовлена к сохранению.";
    } else if (button.dataset.selectWorkspace) {
      const state = readWorkspaceState();
      if (state.workspaces.some((space) => space.id === button.dataset.selectWorkspace)) {
        state.activeId = button.dataset.selectWorkspace;
        if (writeState("mora-workspaces", state)) {
          renderWorkspaces(target);
          notify("Активное рабочее пространство изменено.");
        }
      }
    } else if (button.dataset.removeWorkspace) {
      const state = readWorkspaceState();
      if (state.workspaces.length <= 1) return;
      state.workspaces = state.workspaces.filter((space) => space.id !== button.dataset.removeWorkspace);
      if (!state.workspaces.some((space) => space.id === state.activeId)) {
        state.activeId = state.workspaces[0].id;
      }
      if (writeState("mora-workspaces", state)) {
        renderWorkspaces(target);
        notify("Рабочее пространство удалено.");
      }
    } else if (button.dataset.action === "save-doc") {
      const doc = { title: $("[data-doc-title]", target).value.trim() || "Без названия", body: $("[data-doc-body]", target).value, updatedAt: new Date().toISOString() };
      const status = $("[data-doc-status]", target);
      status.textContent = writeState("documents", doc) ? "Сохранено в локальном профиле браузера." : "Не удалось сохранить: хранилище недоступно.";
    } else if (button.dataset.action === "export-doc") {
      const doc = { title: $("[data-doc-title]", target).value.trim() || "document", body: $("[data-doc-body]", target).value };
      downloadBlob(doc.body, safeFileName(doc.title) + ".md", "text/markdown;charset=utf-8");
      $("[data-doc-status]", target).textContent = "Markdown-файл подготовлен к загрузке браузером.";
    } else if (button.dataset.action === "trash-doc") {
      const doc = { title: $("[data-doc-title]", target).value.trim() || "Без названия", body: $("[data-doc-body]", target).value };
      if (pushToTrash({ kind: "document", ...doc }) && writeState("documents", { title: "Новая заметка", body: "" })) {
        $("[data-doc-title]", target).value = "Новая заметка";
        $("[data-doc-body]", target).value = "";
        $("[data-doc-status]", target).textContent = "Документ перемещён в локальную корзину.";
      }
    } else if (button.dataset.action === "empty-trash") {
      writeState("trash", []);
      renderTrash(target);
    } else if (button.dataset.action === "refresh-disk") {
      refreshDisk(target);
    } else if (button.dataset.action === "persist-storage") {
      requestPersistentStorage(target);
    } else if (button.dataset.action === "export-workspace") {
      downloadBlob(JSON.stringify(createSnapshot(), null, 2), "duck-workspace-" + localDate() + ".json", "application/json;charset=utf-8");
      $("[data-download-status]", target).textContent = "Снимок сформирован из локальных данных текущего браузерного профиля.";
    } else if (button.dataset.copyText) {
      copyText(button.dataset.copyText).then((ok) => notify(ok ? "Команда скопирована." : "Не удалось скопировать текст."));
    } else if (button.dataset.copyClone) {
      copyText(button.dataset.copyClone).then((ok) => notify(ok ? "Команда Git скопирована." : "Не удалось скопировать команду."));
    } else if (button.dataset.restoreTrash) {
      restoreTrashItem(button.dataset.restoreTrash, target);
    } else if (button.dataset.removeTrash) {
      const list = readState("trash", []);
      writeState("trash", (Array.isArray(list) ? list : []).filter((item) => item.id !== button.dataset.removeTrash));
      renderTrash(target);
    } else if (button.dataset.removeExpense) {
      removeEntry("kabon", button.dataset.removeExpense);
      renderExpenses(target);
    } else if (button.dataset.removeGame) {
      removeEntry("illidia", button.dataset.removeGame);
      renderGames(target);
    } else if (button.dataset.removeDevice) {
      removeEntry("unify", button.dataset.removeDevice);
      renderDevices(target);
    } else if (button.dataset.removeWaypoint) {
      const entries = readState("po", []);
      if (writeState("po", (Array.isArray(entries) ? entries : []).filter((item) => item.id !== button.dataset.removeWaypoint))) renderWaypoints(target);
    } else if (button.dataset.removeNote) {
      const appId = $("[data-note-list]", target)?.dataset.noteApp;
      if (!appId) return;
      const entries = readState(appId, []);
      const selected = (Array.isArray(entries) ? entries : []).find((item) => item.id === button.dataset.removeNote);
      if (selected && pushToTrash({ kind: appId, ...selected })) {
        writeState(appId, entries.filter((item) => item.id !== button.dataset.removeNote));
        renderNoteEntries(target, appId);
      }
    } else if (button.dataset.action === "save-sparrow") {
      const text = $("[data-sparrow-note]", target).value.slice(0, 12000);
      if (writeState("red-sparrow", { text, updatedAt: new Date().toISOString() })) {
        $("[data-sparrow-status]", target).textContent = "Сохранено локально.";
        notify("Творческие заметки сохранены.");
      }
    } else if (button.dataset.action === "export-sparrow") {
      downloadBlob($("[data-sparrow-note]", target).value, "red-sparrow-notes.md", "text/markdown;charset=utf-8");
    } else if (button.dataset.sceneId) {
      const scenes = readState("gloverty", defaultScenes());
      const updated = scenes.map((scene) => scene.id === button.dataset.sceneId ? { ...scene, enabled: !scene.enabled } : scene);
      if (writeState("gloverty", updated)) renderScenes(target);
    }
  };

  const handleChange = async (event) => {
    if (event.target.matches("[data-files-input]")) {
      selectedFiles = Array.from(event.target.files || []).slice(0, 100);
      let preview = "";
      const textFile = selectedFiles.find((file) => /\.(txt|md|csv|json|log)$/iu.test(file.name));
      if (textFile && textFile.size <= MAX_TEXT_BYTES) {
        try { preview = (await textFile.text()).slice(0, MAX_TEXT_BYTES); }
        catch { preview = "Не удалось прочитать выбранный текстовый файл."; }
      } else if (textFile) {
        preview = "Предпросмотр ограничен размером 128 КиБ; файл не загружен в память.";
      }
      renderFileList(target, selectedFiles, preview);
    } else if (event.target.matches("[data-bridge-file]")) {
      const file = event.target.files && event.target.files[0];
      const report = $("[data-bridge-report]", target);
      if (!file) return;
      if (file.size > 100 * 1024 * 1024) { report.textContent = "Файл больше лимита инспектора (100 МиБ)."; return; }
      try {
        const buffer = await file.slice(0, 4096).arrayBuffer();
        const result = inspectBinaryHeader(buffer);
        report.textContent = file.name + "\n" + fileSize(file.size) + "\n" + JSON.stringify(result, null, 2);
      } catch {
        report.textContent = "Не удалось прочитать заголовок выбранного файла.";
      }
    } else if (event.target.matches("[data-share-check]")) {
      const saved = readState("seu-beu", {});
      const state = saved && typeof saved === "object" && !Array.isArray(saved) ? saved : {};
      state[event.target.dataset.shareCheck] = event.target.checked;
      writeState("seu-beu", state);
      renderShareChecklist(target);
    } else if (event.target.matches("[data-vhs-files]")) {
      const grid = $("[data-vhs-grid]", target);
      grid.replaceChildren();
      objectUrls.forEach((url) => URL.revokeObjectURL(url));
      objectUrls.clear();
      const files = Array.from(event.target.files || [])
        .filter((file) => (file.type.startsWith("image/") || file.type.startsWith("video/")) &&
          file.size <= 100 * 1024 * 1024)
        .slice(0, 40);
      for (const file of files) {
        const url = URL.createObjectURL(file);
        objectUrls.add(url);
        const figure = document.createElement("figure");
        let media;
        if (file.type.startsWith("video/")) {
          media = document.createElement("video");
          media.muted = true;
          media.defaultMuted = true;
          media.volume = 0;
          media.playsInline = true;
          media.preload = "metadata";
          media.controls = false;
        } else {
          media = document.createElement("img");
          media.alt = file.name;
        }
        media.src = url;
        if (file.type.startsWith("video/")) {
          const previewId = "vhs-" + objectUrls.size.toString(36);
          media.dataset.vhsId = previewId;
          const toggle = document.createElement("button");
          toggle.type = "button";
          toggle.dataset.vhsToggle = previewId;
          toggle.className = "duck-vhs-play";
          toggle.textContent = "Просмотреть без звука";
          media.addEventListener("ended", () => { toggle.textContent = "Просмотреть без звука"; });
          figure.append(media, toggle);
        } else {
          figure.append(media);
        }
        const caption = document.createElement("figcaption");
        caption.textContent = file.name + " · " + fileSize(file.size) +
          (file.type.startsWith("video/") ? " · muted preview" : "");
        figure.append(caption);
        grid.append(figure);
      }
    } else if (event.target.matches("[data-cloud-import]")) {
      const file = event.target.files && event.target.files[0];
      const status = $("[data-cloud-status]", target);
      if (!file || !status) return;
      if (file.size > MAX_BACKUP_BYTES) {
        status.textContent = "Файл превышает лимит резервной копии (4 МиБ).";
        event.target.value = "";
        return;
      }
      try {
        const parsed = JSON.parse(await file.text());
        const result = applyWorkspaceSnapshot(parsed);
        status.textContent = result.message;
        if (result.ok) notify(result.message);
      } catch {
        status.textContent = "Не удалось прочитать JSON. Данные профиля не изменены.";
      }
      event.target.value = "";
    } else if (event.target.matches("[data-kavun-files]")) {
      const grid = $("[data-kavun-grid]", target);
      grid.replaceChildren();
      objectUrls.forEach((url) => URL.revokeObjectURL(url));
      objectUrls.clear();
      const files = Array.from(event.target.files || []).filter((file) => file.type.startsWith("image/")).slice(0, 60);
      for (const file of files) {
        const url = URL.createObjectURL(file);
        objectUrls.add(url);
        const figure = document.createElement("figure");
        const image = document.createElement("img");
        image.src = url;
        image.alt = file.name;
        const caption = document.createElement("figcaption");
        caption.textContent = file.name + " · " + fileSize(file.size);
        figure.append(image, caption);
        grid.append(figure);
      }
      $("[data-kavun-status]", target).textContent = files.length + " изображений доступны только в этой сессии галереи.";
    }
  };

  const handleInput = (event) => {
    if (event.target.matches("[data-doc-title], [data-doc-body]")) {
      const status = $("[data-doc-status]", target);
      if (status) status.textContent = "Есть несохранённые изменения.";
    }
  };

  target.addEventListener("submit", handleSubmit);
  target.addEventListener("click", handleClick);
  target.addEventListener("change", handleChange);
  target.addEventListener("input", handleInput);

  return () => {
    target.removeEventListener("submit", handleSubmit);
    target.removeEventListener("click", handleClick);
    target.removeEventListener("change", handleChange);
    target.removeEventListener("input", handleInput);
    objectUrls.forEach((url) => URL.revokeObjectURL(url));
    objectUrls.clear();
  };
}

function renderProjectList(target) {
  const host = $("[data-project-list]", target);
  const items = readState("projects", []);
  host.replaceChildren();
  if (!Array.isArray(items) || !items.length) {
    host.innerHTML = emptyState("Проекты ещё не добавлены.");
    return;
  }
  items.forEach((item) => {
    const row = document.createElement("article");
    row.className = "duck-concept-row duck-concept-row-actions";
    const title = document.createElement("strong");
    title.textContent = item.title;
    const description = document.createElement("span");
    description.textContent = item.description || "Без описания";
    const remove = document.createElement("button");
    remove.type = "button";
    remove.className = "danger";
    remove.dataset.removeProject = item.id;
    remove.textContent = "В корзину";
    row.append(title, description, remove);
    host.append(row);
  });
  host.addEventListener("click", (event) => {
    const button = event.target.closest("[data-remove-project]");
    if (!button) return;
    const list = readState("projects", []);
    const item = (Array.isArray(list) ? list : []).find((entry) => entry.id === button.dataset.removeProject);
    if (item && pushToTrash({ kind: "project", ...item })) {
      writeState("projects", list.filter((entry) => entry.id !== item.id));
      renderProjectList(target);
    }
  }, { once: true });
}

function renderExpenses(target) {
  const list = readState("kabon", []);
  const items = Array.isArray(list) ? list : [];
  const total = items.reduce((sum, item) => sum + (Number(item.amount) || 0), 0);
  $("[data-expense-summary]", target).innerHTML =
    '<article><span>Записей</span><strong>' + items.length + '</strong><small>Локальный журнал</small></article>' +
    '<article><span>Всего</span><strong>' + new Intl.NumberFormat("ru-RU", { maximumFractionDigits: 2 }).format(total) + '</strong><small>Введённые суммы</small></article>';
  const host = $("[data-expense-list]", target);
  host.replaceChildren();
  if (!items.length) { host.innerHTML = emptyState("Добавьте первую запись о расходе."); return; }
  items.forEach((item) => {
    const row = document.createElement("article");
    row.className = "duck-concept-row duck-concept-row-actions";
    const info = document.createElement("div");
    const title = document.createElement("strong");
    title.textContent = item.category;
    const detail = document.createElement("span");
    detail.textContent = item.date;
    info.append(title, detail);
    const amount = document.createElement("strong");
    amount.textContent = new Intl.NumberFormat("ru-RU", { maximumFractionDigits: 2 }).format(item.amount);
    const remove = document.createElement("button");
    remove.type = "button";
    remove.dataset.removeExpense = item.id;
    remove.className = "danger";
    remove.textContent = "Удалить";
    row.append(info, amount, remove);
    host.append(row);
  });
}

function renderGames(target) {
  const items = readState("illidia", []);
  const host = $("[data-game-list]", target);
  host.replaceChildren();
  if (!Array.isArray(items) || !items.length) { host.innerHTML = emptyState("Добавьте игру, чтобы собрать собственную библиотеку."); return; }
  items.forEach((game) => {
    const row = document.createElement("article");
    row.className = "duck-concept-row duck-concept-row-actions";
    const info = document.createElement("div");
    const title = document.createElement("strong");
    title.textContent = game.title;
    const detail = document.createElement("span");
    detail.textContent = game.store || "Локальная запись";
    info.append(title, detail);
    if (game.url) {
      const link = document.createElement("a");
      link.href = game.url; link.target = "_blank"; link.rel = "noopener noreferrer";
      link.textContent = "Открыть магазин ↗"; row.append(info, link);
    } else row.append(info);
    const remove = document.createElement("button");
    remove.type = "button"; remove.dataset.removeGame = game.id; remove.className = "danger"; remove.textContent = "Удалить";
    row.append(remove); host.append(row);
  });
}

function renderWaypoints(target) {
  const entries = readState("po", []);
  const host = $("[data-waypoint-list]", target);
  host.replaceChildren();
  if (!Array.isArray(entries) || !entries.length) {
    host.innerHTML = emptyState("Точки маршрута ещё не добавлены.");
    return;
  }
  entries.forEach((point) => {
    const row = document.createElement("article");
    row.className = "duck-concept-row duck-concept-row-actions";
    const info = document.createElement("div");
    const title = document.createElement("strong");
    title.textContent = point.name;
    const detail = document.createElement("span");
    detail.textContent = [point.place, point.note].filter(Boolean).join(" · ") || "Без дополнительной информации";
    info.append(title, detail);
    const remove = document.createElement("button");
    remove.type = "button"; remove.className = "danger";
    remove.dataset.removeWaypoint = point.id; remove.textContent = "Удалить";
    row.append(info, remove); host.append(row);
  });
}

function renderNoteEntries(target, appId) {
  const entries = readState(appId, []);
  const host = $("[data-note-list]", target);
  host.replaceChildren();
  if (!Array.isArray(entries) || !entries.length) {
    host.innerHTML = emptyState("Записей пока нет.");
    return;
  }
  entries.forEach((entry) => {
    const row = document.createElement("article");
    row.className = "duck-concept-row duck-concept-row-actions";
    const info = document.createElement("div");
    const title = document.createElement("strong"); title.textContent = entry.title;
    const body = document.createElement("span"); body.textContent = String(entry.body || "").slice(0, 220);
    info.append(title, body);
    const remove = document.createElement("button");
    remove.type = "button"; remove.className = "danger";
    remove.dataset.removeNote = entry.id; remove.textContent = "В корзину";
    row.append(info, remove); host.append(row);
  });
}

function renderShareChecklist(target) {
  const checks = [
    ["recipient", "Проверен получатель и адрес передачи"],
    ["scope", "Выбраны только нужные материалы"],
    ["permissions", "Проверены права доступа"],
    ["retention", "Уточнён срок хранения и дальнейшее использование"]
  ];
  const saved = readState("seu-beu", {});
  const state = saved && typeof saved === "object" ? saved : {};
  const host = $("[data-share-checks]", target);
  host.replaceChildren();
  checks.forEach(([id,label]) => {
    const row = document.createElement("label");
    row.className = "duck-concept-row";
    const copy = document.createElement("strong"); copy.textContent = label;
    const input = document.createElement("input");
    input.type = "checkbox"; input.dataset.shareCheck = id;
    input.checked = state[id] === true; input.setAttribute("aria-label", label);
    row.append(copy,input); host.append(row);
  });
  $("[data-share-status]", target).textContent =
    checks.filter(([id]) => state[id] === true).length + " из " + checks.length + " проверок отмечено.";
}

function readWorkspaceState() {
  const value = readState("mora-workspaces", defaultWorkspaces());
  if (!value || typeof value !== "object" || Array.isArray(value) ||
      value.version !== 1 || !Array.isArray(value.workspaces)) {
    return defaultWorkspaces();
  }
  const workspaces = value.workspaces.filter((space) =>
    space && typeof space.id === "string" && typeof space.name === "string"
  ).slice(0, 20);
  if (!workspaces.length) return defaultWorkspaces();
  const activeId = workspaces.some((space) => space.id === value.activeId)
    ? value.activeId : workspaces[0].id;
  return { version: 1, activeId, workspaces };
}

function renderWorkspaces(target) {
  const state = readWorkspaceState();
  const current = state.workspaces.find((space) => space.id === state.activeId) || state.workspaces[0];
  const currentLabel = $("[data-workspace-current]", target);
  if (currentLabel) currentLabel.textContent = current.name;
  const host = $("[data-workspace-list]", target);
  host.replaceChildren();

  state.workspaces.forEach((space) => {
    const active = space.id === state.activeId;
    const row = document.createElement("article");
    row.className = "duck-concept-row duck-concept-row-actions" + (active ? " is-active" : "");
    const info = document.createElement("div");
    const name = document.createElement("strong");
    name.textContent = space.name;
    const detail = document.createElement("span");
    detail.textContent = active ? "Активное пространство" : "Локальный профиль · " +
      new Date(space.createdAt).toLocaleDateString("ru-RU");
    info.append(name, detail);

    const select = document.createElement("button");
    select.type = "button";
    select.dataset.selectWorkspace = space.id;
    select.textContent = active ? "Активно" : "Открыть";
    select.disabled = active;

    const remove = document.createElement("button");
    remove.type = "button";
    remove.className = "danger";
    remove.dataset.removeWorkspace = space.id;
    remove.textContent = "Удалить";
    remove.disabled = state.workspaces.length <= 1;

    row.append(info, select, remove);
    host.append(row);
  });
  const form = $("[data-workspace-form]", target);
  const submit = form && form.querySelector('button[type="submit"]');
  if (submit) submit.disabled = state.workspaces.length >= 20;
}

function appendHostMetric(host, label, value, detail) {
  const card = document.createElement("article");
  const title = document.createElement("span");
  title.textContent = label;
  const amount = document.createElement("strong");
  amount.textContent = value;
  const description = document.createElement("small");
  description.textContent = detail;
  card.append(title, amount, description);
  host.append(card);
}

function renderHostMetrics(target) {
  const host = $("[data-host-metrics]", target);
  const status = $("[data-host-metrics-status]", target);
  host.replaceChildren();

  const cores = Number.isFinite(navigator.hardwareConcurrency) && navigator.hardwareConcurrency > 0
    ? String(navigator.hardwareConcurrency) : "Недоступно";
  appendHostMetric(host, "Логические потоки", cores, "navigator.hardwareConcurrency · подсказка браузера");

  const memory = Number.isFinite(navigator.deviceMemory) && navigator.deviceMemory > 0
    ? navigator.deviceMemory + " ГиБ" : "Недоступно";
  appendHostMetric(host, "Оценка RAM", memory, "navigator.deviceMemory · округлённая оценка");

  appendHostMetric(host, "Сетевое состояние", navigator.onLine ? "Онлайн" : "Офлайн",
    "navigator.onLine · состояние соединения страницы");

  const width = Number.isFinite(screen.width) ? screen.width : null;
  const height = Number.isFinite(screen.height) ? screen.height : null;
  const ratio = Number.isFinite(window.devicePixelRatio) ? window.devicePixelRatio.toFixed(2) : "—";
  appendHostMetric(host, "Экран", width && height ? width + " × " + height : "Недоступно",
    "CSS px · DPR " + ratio);

  const connection = navigator.connection || navigator.mozConnection || navigator.webkitConnection;
  const connectionValue = connection
    ? [connection.effectiveType, Number.isFinite(connection.downlink) ? connection.downlink + " Мбит/с" : null]
        .filter(Boolean).join(" · ") || "Часть полей скрыта"
    : "Недоступно";
  appendHostMetric(host, "Сеть", connectionValue,
    connection ? "Network Information API · ориентировочные данные" : "Network Information API не предоставлен");

  const heap = performance && performance.memory &&
    Number.isFinite(performance.memory.usedJSHeapSize)
    ? fileSize(performance.memory.usedJSHeapSize) : "Недоступно";
  appendHostMetric(host, "JS heap", heap,
    "Память JavaScript текущей вкладки · не вся RAM");

  if (status) status.textContent =
    "Снято " + new Date().toLocaleTimeString("ru-RU") +
    ". Отсутствующие датчики помечены как недоступные.";
}

function renderDevices(target) {
  const items = readState("unify", []);
  const host = $("[data-device-list]", target);
  host.replaceChildren();
  if (!Array.isArray(items) || !items.length) { host.innerHTML = emptyState("Реестр устройств пуст. Добавьте устройство вручную."); return; }
  items.forEach((device) => {
    const row = document.createElement("article");
    row.className = "duck-concept-row duck-concept-row-actions";
    const info = document.createElement("div");
    const title = document.createElement("strong");
    title.textContent = device.name;
    const detail = document.createElement("span");
    detail.textContent = device.kind || "Тип не указан";
    info.append(title, detail);
    const remove = document.createElement("button");
    remove.type = "button"; remove.dataset.removeDevice = device.id; remove.className = "danger"; remove.textContent = "Удалить";
    row.append(info, remove); host.append(row);
  });
}

function defaultScenes() {
  return [
    { id: "focus", title: "Рабочий режим", detail: "Режим фокуса Mora", enabled: false },
    { id: "quiet", title: "Тихий вечер", detail: "Снижение движения интерфейса", enabled: false },
    { id: "compact", title: "Компактное рабочее место", detail: "Сценарий для локальных приложений", enabled: false }
  ];
}

function renderScenes(target) {
  let items = readState("gloverty", null);
  if (!Array.isArray(items)) { items = defaultScenes(); writeState("gloverty", items); }
  const host = $("[data-scene-list]", target);
  host.replaceChildren();
  items.forEach((scene) => {
    const row = document.createElement("article");
    row.className = "duck-concept-row duck-concept-row-actions";
    const info = document.createElement("div");
    const title = document.createElement("strong");
    title.textContent = scene.title;
    const detail = document.createElement("span");
    detail.textContent = scene.detail;
    info.append(title, detail);
    const toggle = document.createElement("button");
    toggle.type = "button";
    toggle.dataset.sceneId = scene.id;
    toggle.setAttribute("aria-pressed", String(scene.enabled));
    toggle.textContent = scene.enabled ? "Включено" : "Выключено";
    row.append(info, toggle); host.append(row);
  });
}

function removeEntry(appId, id) {
  const list = readState(appId, []);
  const item = (Array.isArray(list) ? list : []).find((entry) => entry.id === id);
  if (item && pushToTrash({ kind: appId, ...item })) {
    writeState(appId, list.filter((entry) => entry.id !== id));
  }
}

function restoreTrashItem(id, target) {
  const items = readState("trash", []);
  const list = Array.isArray(items) ? items : [];
  const item = list.find((entry) => entry.id === id);
  if (!item) return;
  const { deletedAt, kind, id: itemId, ...rest } = item;
  if (kind === "document") {
    if (!writeState("documents", { title: rest.title || "Восстановленный документ", body: rest.body || "", restoredAt: new Date().toISOString() })) return;
  } else {
    const destinations = new Set([
      "project", "kabon", "illidia", "unify", "po", "poi", "poi-2", "love-il"
    ]);
    if (!destinations.has(kind)) {
      notify("Для этого типа записи восстановление из корзины пока не поддерживается.");
      return;
    }
    const destination = kind === "project" ? "projects" : kind;
    const current = readState(destination, []);
    const restored = { id: Date.now().toString(36), ...rest };
    if (!writeState(destination, [restored, ...(Array.isArray(current) ? current : [])].slice(0, MAX_ROWS))) return;
  }
  writeState("trash", list.filter((entry) => entry.id !== itemId));
  renderTrash(target);
  notify("Запись восстановлена.");
}

async function refreshDisk(target) {
  const host = $("[data-disk-metrics]", target);
  const status = $("[data-disk-status]", target);
  if (!navigator.storage || typeof navigator.storage.estimate !== "function") {
    host.innerHTML = emptyState("Браузер не предоставил оценку квоты сайта.");
    status.textContent = "Доступность Storage API зависит от браузера.";
    return;
  }
  try {
    const estimate = await navigator.storage.estimate();
    const usage = Number(estimate.usage) || 0;
    const quota = Number(estimate.quota) || 0;
    const percent = quota > 0 ? Math.min(100, usage / quota * 100) : 0;
    host.innerHTML =
      '<article><span>Занято</span><strong>' + fileSize(usage) + '</strong><small>Данные этого origin</small></article>' +
      '<article><span>Оценка квоты</span><strong>' + fileSize(quota) + '</strong><small>Не физический диск</small></article>' +
      '<article><span>Использовано</span><strong>' + percent.toFixed(1) + '%</strong><small>Приблизительная доля</small></article>';
    status.textContent = "Оценка относится только к текущему браузерному хранилищу.";
  } catch {
    host.innerHTML = emptyState("Не удалось получить оценку браузерного хранилища.");
  }
}

async function requestPersistentStorage(target) {
  const status = $("[data-disk-status]", target);
  if (!navigator.storage || typeof navigator.storage.persist !== "function") {
    status.textContent = "Запрос постоянного хранения не поддерживается этим браузером.";
    return;
  }
  try {
    const granted = await navigator.storage.persist();
    status.textContent = granted
      ? "Браузер разрешил постоянное хранение данных этого сайта."
      : "Браузер не предоставил постоянное хранение. Данные могут быть очищены политикой браузера.";
  } catch {
    status.textContent = "Не удалось запросить постоянное хранение.";
  }
}

function safeFileName(value) {
  return String(value || "document").trim().replace(/[\\/:*?"<>|]+/gu, "-").slice(0, 64) || "document";
}

function downloadBlob(content, filename, type) {
  const blob = new Blob([content], { type });
  const url = URL.createObjectURL(blob);
  const anchor = document.createElement("a");
  anchor.href = url;
  anchor.download = filename;
  document.body.append(anchor);
  anchor.click();
  anchor.remove();
  window.setTimeout(() => URL.revokeObjectURL(url), 1000);
}

async function copyText(value) {
  try {
    if (navigator.clipboard && typeof navigator.clipboard.writeText === "function") {
      await navigator.clipboard.writeText(value);
      return true;
    }
  } catch {}
  return false;
}

const SUITE_GROUPS = [
  {
    title: "РАБОЧЕЕ ПРОСТРАНСТВО",
    items: [
      ["files", "Файлы", "▤"], ["projects", "Проекты", "▣"],
      ["mora-workspaces", "Пространства", "◫"], ["documents", "Документы", "▤"],
      ["downloads", "Экспорт", "↓"], ["dak-cloud", "Duck Cloud", "☁"],
      ["trash", "Корзина", "⌫"]
    ]
  },
  {
    title: "ИНСТРУМЕНТЫ",
    items: [
      ["terminal", "Терминал", ">_"], ["git", "Git", "⑂"],
      ["disk", "Хранилище", "▱"], ["duckbridge", "DuckBridge", "⇄"],
      ["abriganza", "Архивы", "▤"], ["provenance", "Proof", "⌁"],
      ["mora-monitor", "Mora Monitor", "⌁"], ["kaskad-studio", "Kaskad Mat Studio", "∑"]
    ]
  },
  {
    title: "ПРИЛОЖЕНИЯ",
    items: [
      ["kavun", "Kavun", "◒"], ["kabon", "Ka-bon", "₴"],
      ["gloverty", "Gloverty", "ϟ"], ["illidia", "Illidia", "⌘"],
      ["unify", "Unify", "∞"], ["po", "Po · Маршруты", "⌖"],
      ["potreby", "Potreby · Fighting", "⚔"], ["vhs-visual-studio", "VHS Visual Studio", "▨"]
    ]
  },
  {
    title: "ЗАМЕТКИ И КОЛЛЕКЦИИ",
    items: [
      ["poi", "Быстрые заметки", "✎"], ["poi-2", "База знаний", "▧"],
      ["love-il", "Личный дневник", "♡"], ["seu-beu", "Проверка обмена", "◇"],
      ["red-sparrow", "Red Sparrow", "雀"]
    ]
  },
  {
    title: "СИСТЕМА И ДОСТУП",
    items: [
      ["mora-ai", "Duck AI", "✦"], ["security", "Sentinel", "◇"],
      ["updates", "Restore", "↶"], ["workspace", "Control", "⌘"],
      ["desktop", "Duck Desktop", "▦"]
    ]
  },
  {
    title: "WORKBENCHES",
    items: [
      ["reaper-workbench", "Reaper", "R"], ["pytyliki-workbench", "Pytyliki", "P"],
      ["oplague-workbench", "OPlague", "O"], ["ventusample-workbench", "VentuSample", "V"]
    ]
  }
];

export const SUITE_MODULES = SUITE_GROUPS.flatMap((group) =>
  group.items.map(([id, name, glyph]) => ({ id, name, glyph, group: group.title }))
);

function suiteOverviewMarkup() {
  const projects = readState("projects", []);
  const expenses = readState("kabon", []);
  const games = readState("illidia", []);
  const projectCount = Array.isArray(projects) ? projects.length : 0;
  const expenseCount = Array.isArray(expenses) ? expenses.length : 0;
  const gameCount = Array.isArray(games) ? games.length : 0;
  const documentState = readState("documents", null);
  const hasDocument = Boolean(documentState && String(documentState.body || "").trim());
  const quick = [
    ["projects", "Создать проект", "Локальная доска задач и инициатив"],
    ["documents", "Открыть заметки", "Документы и экспорт Markdown"],
    ["kaskad-studio", "Математическая студия", "Точное ядро K3 и научные данные"],
    ["duckbridge", "Проверить файл", "Безопасная инспекция PE и ELF"]
  ];
  return '<div class="duck-suite-overview">' +
    '<section class="duck-suite-welcome"><div><span class="duck-suite-eyebrow">DUCK OS · MORA WORKSPACE</span>' +
    '<h2>Одна среда. Все инструменты.</h2><p>Рабочее пространство объединяет файлы, проекты, вычисления и приложения в одном окне.</p></div>' +
    '<span class="duck-suite-mark">D</span></section>' +
    '<div class="duck-suite-stats">' +
    '<article><span>Проекты</span><strong>' + projectCount + '</strong><small>Локальные записи</small></article>' +
    '<article><span>Расходы</span><strong>' + expenseCount + '</strong><small>Ручной журнал Ka-bon</small></article>' +
    '<article><span>Игры</span><strong>' + gameCount + '</strong><small>Локальная библиотека</small></article>' +
    '<article><span>Заметки</span><strong>' + (hasDocument ? "1" : "0") + '</strong><small>Документ в профиле</small></article>' +
    '</div><div class="duck-suite-section-heading"><div><span>БЫСТРЫЙ ДОСТУП</span><h3>Продолжить работу</h3></div><small>Выберите инструмент</small></div>' +
    '<div class="duck-suite-quick">' + quick.map(([id, title, detail]) =>
      '<button type="button" data-suite-open="' + id + '"><span>' +
      escapeHTML(SUITE_MODULES.find((module) => module.id === id)?.glyph || "◇") +
      '</span><strong>' + escapeHTML(title) + '</strong><small>' + escapeHTML(detail) +
      '</small><i>Открыть ↗</i></button>'
    ).join("") + '</div>' +
    '<div class="duck-suite-footnote">Данные хранятся локально в профиле браузера. Нативные процессы запускаются только через соответствующие приложения Duck и не имитируются браузерной оболочкой.</div>' +
    '</div>';
}

export function mountConceptSuite(target, options = {}) {
  if (!target) return null;
  const openApp = typeof options.openApp === "function" ? options.openApp : () => {};
  const notify = typeof options.notify === "function" ? options.notify : () => {};
  const renderLegacyPanel = typeof options.renderLegacyPanel === "function"
    ? options.renderLegacyPanel : null;
  let activeModule = "overview";
  let disposeModule = null;
  let disposed = false;

  target.classList.add("duck-suite-host");
  target.innerHTML =
    '<div class="duck-suite">' +
      '<aside class="duck-suite-sidebar">' +
        '<div class="duck-suite-brand"><span class="duck-suite-brand-mark">D</span><div><strong>Duck Suite</strong><small>MORA WORKSPACE</small></div></div>' +
        '<label class="duck-suite-search"><span>⌕</span><input data-suite-search type="search" placeholder="Найти приложение…" autocomplete="off" aria-label="Найти приложение"></label>' +
        '<nav class="duck-suite-nav" aria-label="Разделы Duck Suite">' +
          '<button type="button" class="duck-suite-nav-item overview active" data-suite-id="overview" aria-current="page"><span>⌂</span><strong>Обзор</strong></button>' +
          SUITE_GROUPS.map((group) =>
            '<div class="duck-suite-nav-group"><span class="duck-suite-nav-caption">' +
            escapeHTML(group.title) + '</span>' +
            group.items.map(([id, name, glyph]) =>
              '<button type="button" class="duck-suite-nav-item" data-suite-id="' + id + '" data-suite-label="' +
              escapeHTML(name.toLocaleLowerCase("ru-RU")) + '"><span>' + escapeHTML(glyph) +
              '</span><strong>' + escapeHTML(name) + '</strong></button>'
            ).join("") + '</div>'
          ).join("") +
        '</nav>' +
        '<div class="duck-suite-sidebar-foot"><span class="duck-suite-live-dot"></span><span>Локальная среда Duck</span></div>' +
      '</aside>' +
      '<main class="duck-suite-main">' +
        '<header class="duck-suite-topbar"><div><span class="duck-suite-topbar-kicker">MORA / WORKSPACE</span><strong data-suite-title>Обзор</strong></div>' +
          '<div class="duck-suite-topbar-meta"><span>LOCAL FIRST</span><span class="duck-suite-topbar-mark">D</span></div></header>' +
        '<section class="duck-suite-content" data-suite-content tabindex="-1"></section>' +
      '</main>' +
    '</div>';

  const nav = $("[data-suite-nav]", target) || $(".duck-suite-nav", target);
  const content = $("[data-suite-content]", target);
  const title = $("[data-suite-title]", target);
  const search = $("[data-suite-search]", target);

  function activate(moduleId) {
    if (disposed) return false;
    const selected = moduleId === "overview" ? null : SUITE_MODULES.find((module) => module.id === moduleId);
    if (moduleId !== "overview" && !selected) return false;
    if (disposeModule) {
      disposeModule();
      disposeModule = null;
    }
    activeModule = moduleId;
    content.dataset.suiteModule = moduleId;
    target.querySelectorAll("[data-suite-id]").forEach((button) => {
      const active = button.dataset.suiteId === moduleId;
      button.classList.toggle("active", active);
      if (active) button.setAttribute("aria-current", "page");
      else button.removeAttribute("aria-current");
    });
    title.textContent = selected ? selected.name : "Обзор";
    content.replaceChildren();
    if (moduleId === "overview") {
      content.innerHTML = suiteOverviewMarkup();
    } else if (LEGACY_SUITE_MODULE_IDS.has(moduleId) && renderLegacyPanel) {
      renderLegacyPanel(moduleId, content);
    } else {
      disposeModule = mountConceptAppPanel(moduleId, content, { openApp, notify });
    }
    return true;
  }

  function filterNavigation(query) {
    const needle = query.trim().toLocaleLowerCase("ru-RU");
    target.querySelectorAll(".duck-suite-nav-item[data-suite-id]").forEach((button) => {
      if (button.dataset.suiteId === "overview") {
        button.hidden = Boolean(needle);
        return;
      }
      const label = button.dataset.suiteLabel || button.textContent.toLocaleLowerCase("ru-RU");
      button.hidden = Boolean(needle) && !label.includes(needle);
    });
    target.querySelectorAll(".duck-suite-nav-group").forEach((group) => {
      group.hidden = !group.querySelector(".duck-suite-nav-item:not([hidden])");
    });
  }

  function onClick(event) {
    const moduleButton = event.target.closest("[data-suite-id], [data-suite-open]");
    if (!moduleButton || !target.contains(moduleButton)) return;
    const moduleId = moduleButton.dataset.suiteId || moduleButton.dataset.suiteOpen;
    if (activate(moduleId)) {
      search.value = "";
      filterNavigation("");
    }
  }
  function onSearch() { filterNavigation(search.value); }
  function onKeyDown(event) {
    if (event.key === "Escape" && search.value) {
      search.value = "";
      filterNavigation("");
    }
    if (event.key === "Enter" && search.value.trim()) {
      const first = target.querySelector(".duck-suite-nav-item[data-suite-id]:not([hidden]):not(.overview)");
      if (first) activate(first.dataset.suiteId);
    }
  }

  target.addEventListener("click", onClick);
  search.addEventListener("input", onSearch);
  search.addEventListener("keydown", onKeyDown);

  const initial = SUITE_MODULES.some((module) => module.id === options.initialModule)
    ? options.initialModule : "overview";
  activate(initial);

  const dispose = () => {
    if (disposed) return;
    disposed = true;
    if (disposeModule) disposeModule();
    target.removeEventListener("click", onClick);
    search.removeEventListener("input", onSearch);
    search.removeEventListener("keydown", onKeyDown);
    target.classList.remove("duck-suite-host");
    target.replaceChildren();
  };
  dispose.openSection = (moduleId) => activate(moduleId);
  dispose.getActiveModule = () => activeModule;
  return dispose;
}
