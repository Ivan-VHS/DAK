const STORE_APPS = Object.freeze([
  ["reaper-terminal", "Reaper Terminal", "System", "Локальная командная строка DAK с безопасными встроенными командами."],
  ["workspaces", "Workspaces", "System", "Профили рабочих контекстов и быстрый переход между ними."],
  ["workspace", "Control Center", "System", "Быстрые настройки и переходы к системным инструментам."],
  ["expedition", "Экспедиция", "Files", "Каталог выбранной пользователем папки и файлов."],
  ["system-monitor", "Mora Monitor", "System", "Диагностика доступных параметров браузерной среды."],
  ["kavun", "Kavun", "Media", "Галерея локально выбранных изображений."],
  ["vhs-planet", "VHS Planet Studio", "Media", "Локальный аудио- и видеоплеер на движке браузера."],
  ["dak-cloud", "DAK Cloud", "System", "Экспорт и импорт выбранных настроек без облачной синхронизации."],
  ["dak-settings", "Settings", "System", "Масштаб, плотность и доступность оболочки."]
]);

const WORKSPACES = Object.freeze([
  { id: "work", name: "Работа", detail: "Терминал, документы, файлы и инструменты разработки.", apps: "Reaper Terminal · Экспедиция · Control Center" },
  { id: "studio", name: "Студия", detail: "Галерея, медиатека и производственные инструменты.", apps: "Kavun · VHS Planet Studio · Cockos" },
  { id: "play", name: "Игры", detail: "Игровые библиотеки и системная диагностика.", apps: "Illidia · GameCharager · Mora Boost" },
  { id: "focus", name: "Фокус", detail: "Минимальный набор инструментов без лишних отвлечений.", apps: "Reaper Terminal · Poi · Control Center" }
]);

const CLOUD_KEYS = Object.freeze([
  "duckos.mora.launcher-favorites.v1",
  "mora.commons.favorites.v1",
  "dakos.mora.setupup.v1",
  "dakos.mora.concrete-thump.v1",
  "dakos.mora.workspaces.v1",
  "dakos.mora.ui-prefs.v1"
]);

const objectUrls = new WeakMap();
const mediaFiles = new WeakMap();

export const MORA_V3_APP_DEFINITIONS = Object.freeze({
  "dak-store": { name: "DAK Store", subtitle: "Каталог приложений", color: "#FFD700", glyph: "▦" },
  "reaper-terminal": { name: "Reaper Terminal", subtitle: "Командная строка", color: "#FFD700", glyph: ">_" },
  workspaces: { name: "Workspaces", subtitle: "Рабочие пространства", color: "#FFD700", glyph: "▱" },
  expedition: { name: "Экспедиция", subtitle: "Файлы и папки", color: "#FFD700", glyph: "▤" },
  "system-monitor": { name: "Mora Monitor", subtitle: "Монитор системы", color: "#FFD700", glyph: "⌁" },
  "vhs-planet": { name: "VHS Planet Studio", subtitle: "Аудио и видео", color: "#FFD700", glyph: "◖" },
  "dak-cloud": { name: "DAK Cloud", subtitle: "Резервные копии", color: "#FFD700", glyph: "☁" },
  "dak-settings": { name: "Settings", subtitle: "Настройки и персонализация", color: "#FFD700", glyph: "⚙" }
});

export function moraV3PanelMarkup(appId) {
  switch (appId) {
    case "dak-store":
      return '<p class="window-kicker">DAK STORE · КАТАЛОГ ПРИЛОЖЕНИЙ</p>' +
        '<h2 class="window-heading">Приложения и инструменты DAK</h2>' +
        '<label class="mora-v3-search"><span>Поиск</span><input type="search" data-store-search placeholder="Название или назначение"></label>' +
        '<div class="mora-v3-store-grid">' +
        STORE_APPS.map(([id, name, category, description]) =>
          '<article class="mora-v3-store-card" data-store-item data-search="' +
          (name + " " + category + " " + description).toLowerCase().replace(/&/g, "&amp;").replace(/"/g, "&quot;") +
          '"><span class="mora-v3-eyebrow">' + category + '</span><strong>' + name +
          '</strong><p>' + description + '</p><button type="button" class="action-button" data-store-open="' + id +
          '">Открыть</button></article>').join("") +
        '</div><p class="window-copy">Каталог и запуск встроенных панелей доступны. Удалённая загрузка и установка пакетов появятся после подключения подписанного пакетного менеджера DAK.</p>';
    case "kavun":
      return '<p class="window-kicker">KAVUN · GALLERY</p><h2 class="window-heading">Ваша фототека</h2>' +
        '<label class="file-picker">Добавить изображения<input type="file" data-gallery-files accept="image/*" multiple></label>' +
        '<div class="mora-v3-gallery-grid" data-gallery-grid></div>' +
        '<p class="extension-status" data-gallery-status>Изображения ещё не выбраны. Оригиналы остаются на устройстве.</p>';
    case "reaper-terminal":
      return '<p class="window-kicker">REAPER TERMINAL · DAK USERLAND</p>' +
        '<h2 class="window-heading">Командная строка</h2>' +
        '<div class="mora-v3-terminal"><pre data-terminal-output aria-live="polite">DAK Terminal [host preview]\nВведите help для списка встроенных команд.\nВнешняя оболочка и произвольное выполнение команд отключены.</pre>' +
        '<form data-terminal-form class="mora-v3-terminal-form"><label for="mora-v3-command">dak$</label>' +
        '<input id="mora-v3-command" data-terminal-input maxlength="80" autocomplete="off" spellcheck="false" placeholder="help">' +
        '<button class="action-button" type="submit">Выполнить</button></form></div>' +
        '<p class="window-copy">Это безопасная консоль встроенных справочных команд. Она не запускает системный shell, произвольные программы или код Reaper.</p>';
    case "workspaces":
      return '<p class="window-kicker">WORKSPACES · ПРОФИЛИ РАБОТЫ</p><h2 class="window-heading">Выберите рабочее пространство</h2>' +
        '<div class="mora-v3-workspace-grid">' + WORKSPACES.map((space) =>
          '<button type="button" class="mora-v3-workspace-card" data-workspace-select="' + space.id +
          '"><span class="mora-v3-eyebrow">ПРОФИЛЬ</span><strong>' + space.name +
          '</strong><span>' + space.detail + '</span></button>').join("") + '</div>' +
        '<div class="setting-block" data-workspace-detail>Активный профиль: Работа. ' +
        'Профиль меняет локальный выбор рабочего контекста, но пока не создаёт отдельные виртуальные столы композитора.</div>' +
        '<p class="window-copy">Выбор хранится локально в профиле браузера. Управление окнами на уровне ядра/композитора пока не подключено.</p>';
    case "expedition":
      return '<p class="window-kicker">ЭКСПЕДИЦИЯ · FILE EXPLORER</p><h2 class="window-heading">Проводник файлов</h2>' +
        '<p class="window-copy">Выберите папку, чтобы построить локальный список её файлов. Браузер не получает произвольный доступ к диску: список ограничен тем, что вы явно выбрали.</p>' +
        '<label class="file-picker">Выбрать папку<input type="file" data-expedition-files webkitdirectory directory multiple></label>' +
        '<div class="mora-v3-file-summary" data-expedition-summary>Папка ещё не выбрана.</div>' +
        '<ul class="mora-v3-file-list" data-expedition-list></ul>' +
        '<p class="window-copy">Просмотр метаданных без изменения, перемещения или удаления оригиналов. Полный файловый менеджер доступен в нативном Qt-контуре DAK.</p>';
    case "system-monitor":
      return '<p class="window-kicker">MORA MONITOR · BROWSER RUNTIME</p><h2 class="window-heading">Монитор системы</h2>' +
        '<div class="mora-v3-monitor-grid"><article><span>Логические потоки</span><strong data-monitor-threads>Недоступно</strong></article>' +
        '<article><span>Память устройства (подсказка браузера)</span><strong data-monitor-memory>Недоступно</strong></article>' +
        '<article><span>Размер viewport</span><strong data-monitor-viewport>Недоступно</strong></article>' +
        '<article><span>Состояние сети</span><strong data-monitor-network>Недоступно</strong></article></div>' +
        '<p class="system-notice warning"><span class="notice-dot"></span><span>Браузер сообщает только ограниченные подсказки. Это не измерения CPU/RAM/GPU ОС. Полный мониторинг доступен в нативном Mora Monitor, если провайдер поддерживает датчики.</span></p>';
    case "vhs-planet":
      return '<p class="window-kicker">VHS PLANET STUDIO · LOCAL PLAYER</p><h2 class="window-heading">Медиатека и воспроизведение</h2>' +
        '<label class="file-picker">Добавить аудио и видео<input type="file" data-vhs-files accept="audio/*,video/*" multiple></label>' +
        '<div class="mora-v3-player"><audio data-vhs-audio controls hidden></audio><video data-vhs-video controls playsinline hidden></video>' +
        '<p data-vhs-status>Выберите локальный медиафайл, чтобы начать воспроизведение.</p></div>' +
        '<ul class="mora-v3-media-list" data-vhs-list></ul>' +
        '<p class="window-copy">Файлы остаются на устройстве. Воспроизведение выполняется браузерным медиадвижком; системные аудиоустройства и DSP-маршрутизация не изменяются.</p>';
    case "dak-settings":
      return '<p class="window-kicker">SETTINGS · CUSTOMIZATION</p><h2 class="window-heading">Настройки и персонализация</h2>' +
        '<form class="mora-v3-settings" data-settings-form><label>Масштаб интерфейса <output data-settings-scale-value>100%</output>' +
        '<input type="range" min="80" max="140" step="5" value="100" data-settings-scale></label>' +
        '<label>Плотность интерфейса<select data-settings-density><option value="comfortable">Комфортная</option><option value="compact">Компактная</option></select></label>' +
        '<label class="mora-v3-check"><input type="checkbox" data-settings-motion> Уменьшить анимацию</label>' +
        '<p class="window-copy">Единая палитра DAK: чёрный, белый и жёлтый. Цветовые акценты системы не переключаются.</p>' +
        '<button type="submit" class="action-button">Сохранить настройки</button></form>' +
        '<p class="extension-status" data-settings-status>Параметры сохраняются локально в профиле браузера.</p>';
    case "dak-cloud":
      return '<p class="window-kicker">DAK CLOUD · BACKUP BRIDGE</p><h2 class="window-heading">Резервные копии настроек</h2>' +
        '<div class="mora-v3-cloud-stats"><strong>Локальный профиль</strong><span>Экспортируйте выбранные настройки и избранное в файл JSON. Личные заметки и содержимое документов не включаются.</span></div>' +
        '<div class="approval-actions"><button type="button" class="action-button" data-cloud-export>Экспортировать настройки</button>' +
        '<label class="file-picker">Импортировать копию<input type="file" data-cloud-import accept="application/json,.json"></label></div>' +
        '<p class="extension-status" data-cloud-status>Сетевой аккаунт и удалённая синхронизация пока не подключены. Файл резервной копии хранится там, куда вы его сохраните.</p>';
    default:
      return "";
  }
}

function setStatus(root, selector, message) {
  const target = root.querySelector(selector);
  if (target) target.textContent = message;
}

function terminalCommand(command) {
  const normalized = command.trim().toLowerCase();
  switch (normalized) {
    case "help":
      return "Встроенные команды:\nhelp  version  apps  status  date  clear";
    case "version":
      return "DAK Mora host shell · system-apps v3.0\nReaper runtime: не подключён к этой preview-консоли.";
    case "apps":
      return STORE_APPS.map(([, name, category]) => name + "  [" + category + "]").join("\n");
    case "status":
      return "Mora browser shell: active\nNative Qt host desktop: отдельный контур\nDAK kernel session: не подключена";
    case "date":
      return new Date().toLocaleString();
    case "clear":
      return "";
    default:
      return "Команда не найдена. Выполните help. Произвольное выполнение отключено.";
  }
}

function saveWorkspace(root, id) {
  const space = WORKSPACES.find((item) => item.id === id);
  if (!space) return;
  try {
    localStorage.setItem("dakos.mora.workspaces.v1", id);
  } catch {
    setStatus(root, "[data-workspace-detail]", "Не удалось сохранить профиль в локальном хранилище.");
    return;
  }
  root.querySelectorAll("[data-workspace-select]").forEach((button) => {
    button.classList.toggle("active", button.dataset.workspaceSelect === id);
    button.setAttribute("aria-pressed", String(button.dataset.workspaceSelect === id));
  });
  setStatus(root, "[data-workspace-detail]", "Активный профиль: " + space.name + ". " + space.detail + " Инструменты: " + space.apps + ".");
}

function renderExpeditionFiles(root, files) {
  const list = root.querySelector("[data-expedition-list]");
  if (!list) return;
  list.replaceChildren();
  const limited = Array.from(files).slice(0, 500);
  for (const file of limited) {
    const item = document.createElement("li");
    const path = file.webkitRelativePath || file.name;
    item.textContent = path + " · " + file.size.toLocaleString() + " байт";
    list.append(item);
  }
  setStatus(root, "[data-expedition-summary]",
    files.length + " файлов выбрано" + (files.length > limited.length ? "; показаны первые " + limited.length : "") + ".");
}

function revokeUrls(root) {
  for (const url of objectUrls.get(root) || []) URL.revokeObjectURL(url);
  objectUrls.set(root, []);
}

function initializeGallery(root) {
  const picker = root.querySelector("[data-gallery-files]");
  const grid = root.querySelector("[data-gallery-grid]");
  if (!picker || !grid) return;
  picker.addEventListener("change", () => {
    revokeUrls(root);
    grid.replaceChildren();
    const files = Array.from(picker.files || []).filter((file) => file.type.startsWith("image/")).slice(0, 120);
    const urls = [];
    for (const file of files) {
      const url = URL.createObjectURL(file);
      urls.push(url);
      const tile = document.createElement("figure");
      const image = document.createElement("img");
      image.src = url;
      image.alt = file.name;
      image.loading = "lazy";
      const caption = document.createElement("figcaption");
      caption.textContent = file.name;
      tile.append(image, caption);
      grid.append(tile);
    }
    objectUrls.set(root, urls);
    setStatus(root, "[data-gallery-status]", files.length + " изображений готовы к просмотру. Оригиналы не загружались.");
  });
}

function initializeMedia(root) {
  const picker = root.querySelector("[data-vhs-files]");
  const list = root.querySelector("[data-vhs-list]");
  const audio = root.querySelector("[data-vhs-audio]");
  const video = root.querySelector("[data-vhs-video]");
  if (!picker || !list || !audio || !video) return;
  const files = [];
  picker.addEventListener("change", () => {
    revokeUrls(root);
    list.replaceChildren();
    files.length = 0;
    for (const file of Array.from(picker.files || []).slice(0, 100)) {
      if (!file.type.startsWith("audio/") && !file.type.startsWith("video/")) continue;
      files.push({ file, url: URL.createObjectURL(file) });
    }
    objectUrls.set(root, files.map((entry) => entry.url));
    files.forEach(({ file }, index) => {
      const item = document.createElement("li");
      const button = document.createElement("button");
      button.type = "button";
      button.className = "mora-v3-media-item";
      button.dataset.vhsPlay = String(index);
      button.textContent = file.name + " · " + Math.round(file.size / 1024) + " KB";
      item.append(button);
      list.append(item);
    });
    mediaFiles.set(root, files);
    setStatus(root, "[data-vhs-status]", files.length + " локальных файлов добавлено в список.");
  });

  list.addEventListener("click", (event) => {
    const button = event.target.closest("[data-vhs-play]");
    if (!button) return;
    const entry = files[Number(button.dataset.vhsPlay)];
    if (!entry) return;
    const isVideo = entry.file.type.startsWith("video/");
    audio.pause();
    video.pause();
    audio.hidden = isVideo;
    video.hidden = !isVideo;
    const player = isVideo ? video : audio;
    player.src = entry.url;
    player.load();
    player.play().catch(() => {
      setStatus(root, "[data-vhs-status]", "Файл выбран. Нажмите Play в плеере, если автоматический запуск заблокирован.");
    });
    setStatus(root, "[data-vhs-status]", "Сейчас: " + entry.file.name);
  });
}

function exportCloudSettings(root) {
  const settings = {};
  for (const key of CLOUD_KEYS) {
    try {
      const value = localStorage.getItem(key);
      if (value !== null) settings[key] = value;
    } catch {
      setStatus(root, "[data-cloud-status]", "Нет доступа к локальному хранилищу.");
      return;
    }
  }
  const backup = { schema: "dak.mora.settings-backup.v1", exportedAt: new Date().toISOString(), settings };
  const blob = new Blob([JSON.stringify(backup, null, 2)], { type: "application/json" });
  const url = URL.createObjectURL(blob);
  const anchor = document.createElement("a");
  anchor.href = url;
  anchor.download = "dak-mora-settings-backup.json";
  anchor.click();
  URL.revokeObjectURL(url);
  setStatus(root, "[data-cloud-status]", Object.keys(settings).length + " параметров экспортировано в локальный JSON-файл.");
}

async function importCloudSettings(root, file) {
  if (!file || file.size > 1024 * 1024) {
    setStatus(root, "[data-cloud-status]", "Файл пуст или превышает ограничение 1 МБ.");
    return;
  }
  try {
    const backup = JSON.parse(await file.text());
    if (!backup || backup.schema !== "dak.mora.settings-backup.v1" ||
        !backup.settings || typeof backup.settings !== "object" || Array.isArray(backup.settings)) {
      throw new Error("Неподдерживаемая схема резервной копии.");
    }
    const entries = Object.entries(backup.settings);
    if (entries.length > CLOUD_KEYS.length ||
        entries.some(([key, value]) => !CLOUD_KEYS.includes(key) || typeof value !== "string" || value.length > 5000)) {
      throw new Error("Файл содержит неизвестные или некорректные параметры.");
    }
    if (!window.confirm("Импортировать " + entries.length + " выбранных параметров DAK?")) return;
    for (const [key, value] of entries) localStorage.setItem(key, value);
    setStatus(root, "[data-cloud-status]", entries.length + " параметров импортировано. Перезагрузите оболочку для полного применения.");
  } catch (error) {
    setStatus(root, "[data-cloud-status]", error.message || "Не удалось прочитать резервную копию.");
  }
}

export function initializeMoraV3Panel(root, appId) {
  if (!root || root.dataset.moraV3Initialized === "true") return;
  root.dataset.moraV3Initialized = "true";

  if (appId === "dak-store") {
    const search = root.querySelector("[data-store-search]");
    search?.addEventListener("input", () => {
      const query = search.value.trim().toLowerCase();
      root.querySelectorAll("[data-store-item]").forEach((card) => {
        card.hidden = !card.dataset.search.includes(query);
      });
    });
    root.addEventListener("click", (event) => {
      const button = event.target.closest("[data-store-open]");
      if (!button) return;
      const appIdToOpen = button.dataset.storeOpen;
      root.dispatchEvent(new CustomEvent("mora-v3-open-app", { bubbles: true, detail: { appId: appIdToOpen } }));
    });
  }

  if (appId === "kavun") initializeGallery(root);

  if (appId === "reaper-terminal") {
    const form = root.querySelector("[data-terminal-form]");
    const input = root.querySelector("[data-terminal-input]");
    const output = root.querySelector("[data-terminal-output]");
    form?.addEventListener("submit", (event) => {
      event.preventDefault();
      const command = input.value.trim();
      if (!command) return;
      const result = terminalCommand(command);
      output.textContent = output.textContent + "\n\ndak$ " + command + (result ? "\n" + result : "");
      output.scrollTop = output.scrollHeight;
      input.value = "";
    });
  }

  if (appId === "workspaces") {
    let active = "work";
    try {
      const saved = localStorage.getItem("dakos.mora.workspaces.v1");
      if (WORKSPACES.some((item) => item.id === saved)) active = saved;
    } catch {
      active = "work";
    }
    saveWorkspace(root, active);
    root.addEventListener("click", (event) => {
      const button = event.target.closest("[data-workspace-select]");
      if (button) saveWorkspace(root, button.dataset.workspaceSelect);
    });
  }

  if (appId === "expedition") {
    const picker = root.querySelector("[data-expedition-files]");
    picker?.addEventListener("change", () => renderExpeditionFiles(root, picker.files || []));
  }

  if (appId === "system-monitor") {
    const nav = window.navigator;
    setStatus(root, "[data-monitor-threads]", Number.isInteger(nav.hardwareConcurrency) ? String(nav.hardwareConcurrency) : "Скрыто браузером");
    setStatus(root, "[data-monitor-memory]", Number.isFinite(nav.deviceMemory) ? nav.deviceMemory + " GB (hint)" : "Скрыто браузером");
    setStatus(root, "[data-monitor-viewport]", window.innerWidth + " × " + window.innerHeight);
    setStatus(root, "[data-monitor-network]", nav.onLine ? "Онлайн" : "Офлайн");
  }

  if (appId === "vhs-planet") initializeMedia(root);

  if (appId === "dak-settings") {
    const form = root.querySelector("[data-settings-form]");
    const scale = root.querySelector("[data-settings-scale]");
    const scaleValue = root.querySelector("[data-settings-scale-value]");
    const density = root.querySelector("[data-settings-density]");
    const motion = root.querySelector("[data-settings-motion]");
    const status = root.querySelector("[data-settings-status]");
    let saved = { scale: 100, density: "comfortable", reducedMotion: false };
    try {
      const parsed = JSON.parse(localStorage.getItem("dakos.mora.ui-prefs.v1") || "null");
      if (parsed && Number.isInteger(parsed.scale) && parsed.scale >= 80 && parsed.scale <= 140 &&
          (parsed.density === "comfortable" || parsed.density === "compact") &&
          typeof parsed.reducedMotion === "boolean") saved = parsed;
    } catch {
      // Defaults keep the settings panel available when storage is unavailable.
    }
    scale.value = String(saved.scale);
    scaleValue.value = saved.scale + "%";
    density.value = saved.density;
    motion.checked = saved.reducedMotion;
    root.style.fontSize = saved.scale + "%";
    root.dataset.density = saved.density;
    root.dataset.reducedMotion = String(saved.reducedMotion);
    scale.addEventListener("input", () => { scaleValue.value = scale.value + "%"; });
    form.addEventListener("submit", (event) => {
      event.preventDefault();
      const next = {
        scale: Number(scale.value),
        density: density.value === "compact" ? "compact" : "comfortable",
        reducedMotion: motion.checked
      };
      try {
        localStorage.setItem("dakos.mora.ui-prefs.v1", JSON.stringify(next));
        root.style.fontSize = next.scale + "%";
        root.dataset.density = next.density;
        root.dataset.reducedMotion = String(next.reducedMotion);
        status.textContent = "Настройки сохранены в локальном профиле.";
      } catch {
        status.textContent = "Хранилище недоступно: настройки не сохранены.";
      }
    });
  }

  if (appId === "dak-cloud") {
    root.querySelector("[data-cloud-export]")?.addEventListener("click", () => exportCloudSettings(root));
    root.querySelector("[data-cloud-import]")?.addEventListener("change", (event) => importCloudSettings(root, event.target.files?.[0]));
  }
}

export function disposeMoraV3Panel(root) {
  revokeUrls(root);
  const audio = root?.querySelector("[data-vhs-audio]");
  const video = root?.querySelector("[data-vhs-video]");
  for (const player of [audio, video]) {
    if (player) {
      player.pause();
      player.removeAttribute("src");
      player.load();
    }
  }
}
