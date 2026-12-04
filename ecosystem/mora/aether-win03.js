const STORAGE_KEY = "dakos.mora.aether-win03.v1";
const MAX_TASKS = 100;
const MAX_ROUTES = 32;
let generatedId = 0;

export const ARCHETYPES = Object.freeze({
  cable: {
    code: "CABLE-26",
    label: "Кейбл",
    accent: "#f5c518",
    summary: "Собираем задачу в чёткий список, удерживаем контрольные точки и не даём важному затеряться."
  },
  spectre: {
    code: "SPECTRE-07",
    label: "Призрак",
    accent: "#00d9ff",
    summary: "Прозрачный статус каждого этапа: данные читаются быстро, неопределённость остаётся обозначенной."
  },
  ging: {
    code: "GING-MAP",
    label: "Джинг",
    accent: "#4caf50",
    summary: "Связываем точки в гибкую карту и оставляем место для изменения маршрута по ходу работы."
  },
  shanks: {
    code: "SHANKS-01",
    label: "Шанкс",
    accent: "#d32f2f",
    summary: "Выделяем главный шаг, принимаем решение и двигаемся дальше без лишнего шума."
  }
});

const DEFAULT_TASKS = [
  { id: "task-seed-1", text: "Проверить маршрут между узлами А и Б", done: false },
  { id: "task-seed-2", text: "Обновить приоритеты задач на день", done: false },
  { id: "task-seed-3", text: "Сверить рабочее пространство на desktop и mobile", done: false }
];

const DEFAULT_ROUTES = [
  {
    id: "route-seed-a",
    name: "Узел А · Стартовый терминал",
    note: "Проверка исходных данных, подготовка контрольного списка и фиксация точки старта."
  },
  {
    id: "route-seed-b",
    name: "Узел Б · Обходной маршрут",
    note: "Промежуточная точка. Здесь можно пересмотреть порядок остановок и заметки."
  },
  {
    id: "route-seed-c",
    name: "Узел В · Финальный рубеж",
    note: "Сверка результата, закрытие контрольных пунктов и сохранение итоговой заметки."
  }
];

function makeId(prefix) {
  generatedId += 1;
  return prefix + "-" + Date.now().toString(36) + "-" + generatedId.toString(36);
}

function cleanText(value, limit) {
  return typeof value === "string" ? value.trim().slice(0, limit) : "";
}

function normalizeItems(items, prefix, limit, textLimit, withNote) {
  if (!Array.isArray(items)) return [];
  const seen = new Set();
  const normalized = [];
  for (const item of items.slice(0, limit)) {
    if (!item || typeof item !== "object") continue;
    const text = cleanText(item.text ?? item.name, textLimit);
    if (!text) continue;
    let id = cleanText(item.id, 80);
    if (!/^[a-zA-Z0-9:_-]{1,80}$/.test(id) || seen.has(id)) id = makeId(prefix);
    seen.add(id);
    const record = { id, text };
    if (withNote) record.note = cleanText(item.note, 500);
    else record.done = item.done === true;
    normalized.push(record);
  }
  return normalized;
}

export function normalizeAetherState(candidate) {
  const source = candidate && typeof candidate === "object" ? candidate : {};
  const tasks = normalizeItems(source.tasks, "task", MAX_TASKS, 180, false);
  const routes = normalizeItems(source.routes, "route", MAX_ROUTES, 100, true);
  const safeTasks = Array.isArray(source.tasks)
    ? tasks
    : DEFAULT_TASKS.map(item => ({ ...item }));
  const safeRoutes = Array.isArray(source.routes)
    ? routes
    : DEFAULT_ROUTES.map(item => ({
      id: item.id,
      text: item.name,
      note: item.note
    }));
  const selectedRoute = Number.isInteger(source.selectedRoute) ? source.selectedRoute : 0;

  return {
    version: 1,
    theme: source.theme === "light" ? "light" : "dark",
    archetype: Object.prototype.hasOwnProperty.call(ARCHETYPES, source.archetype)
      ? source.archetype
      : "cable",
    compact: source.compact === true,
    selectedRoute: Math.min(Math.max(selectedRoute, 0), Math.max(0, safeRoutes.length - 1)),
    tasks: safeTasks,
    routes: safeRoutes
  };
}

function defaultState() {
  return normalizeAetherState(null);
}

function loadState() {
  try {
    const raw = window.localStorage.getItem(STORAGE_KEY);
    return raw ? normalizeAetherState(JSON.parse(raw)) : defaultState();
  } catch {
    return defaultState();
  }
}

function saveState(state) {
  try {
    window.localStorage.setItem(STORAGE_KEY, JSON.stringify(state));
    return true;
  } catch {
    return false;
  }
}

function makeElement(tag, className, text) {
  const element = document.createElement(tag);
  if (className) element.className = className;
  if (text !== undefined) element.textContent = text;
  return element;
}

export function createAetherWin03Markup() {
  return [
    '<section class="aether-win03" data-aether-root data-theme="dark" data-archetype="cable" data-layout="desktop">',
    '  <header class="aether-header">',
    '    <div class="aether-heading-copy">',
    '      <p class="aether-kicker">SPECTRE-K / FIELD CONSOLE · 2026</p>',
    '      <h2 class="aether-title">TRACKER <span>&amp;</span> ROUTES</h2>',
    '      <p class="aether-subtitle">Рабочая карта задач и контрольных точек</p>',
    '    </div>',
    '    <div class="aether-header-controls">',
    '      <button class="aether-control" type="button" data-aether-action="theme-toggle" aria-label="Переключить тему">MORA LIGHT</button>',
    '      <button class="aether-control" type="button" data-aether-action="compact-toggle" aria-pressed="false">КПК / COMPACT</button>',
    '    </div>',
    '  </header>',
    '  <nav class="aether-archetypes" aria-label="Профиль рабочего режима">',
    '    <button type="button" class="aether-archetype is-active" data-aether-archetype="cable" aria-pressed="true"><span class="aether-arch-mark">01</span><span>Кейбл</span></button>',
    '    <button type="button" class="aether-archetype" data-aether-archetype="spectre" aria-pressed="false"><span class="aether-arch-mark">02</span><span>Призрак</span></button>',
    '    <button type="button" class="aether-archetype" data-aether-archetype="ging" aria-pressed="false"><span class="aether-arch-mark">03</span><span>Джинг</span></button>',
    '    <button type="button" class="aether-archetype" data-aether-archetype="shanks" aria-pressed="false"><span class="aether-arch-mark">04</span><span>Шанкс</span></button>',
    '  </nav>',
    '  <div class="aether-layout">',
    '    <section class="aether-panel aether-route-panel" aria-labelledby="aether-routes-title">',
    '      <div class="aether-panel-head"><div><p class="aether-overline">NAVIGATION / 01</p><h3 id="aether-routes-title">Маршрутные узлы</h3></div><span class="aether-counter" data-route-count>03 NODES</span></div>',
    '      <div class="aether-route-list" data-route-list></div>',
    '      <div class="aether-route-detail"><span class="aether-detail-label">SELECTED NODE / NOTE</span><p data-route-note aria-live="polite">Выберите узел маршрута.</p></div>',
    '      <form class="aether-add-form aether-route-form" data-aether-route-form>',
    '        <label class="aether-field-label" for="aether-route-name">Новая точка</label>',
    '        <input id="aether-route-name" name="route" type="text" maxlength="100" placeholder="Название узла" autocomplete="off" data-route-name required>',
    '        <input name="note" type="text" maxlength="500" placeholder="Короткая заметка (необязательно)" data-route-note-input>',
    '        <button class="aether-button aether-button-secondary" type="submit">Добавить узел <span>+</span></button>',
    '      </form>',
    '    </section>',
    '    <section class="aether-panel aether-task-panel" aria-labelledby="aether-tasks-title">',
    '      <div class="aether-panel-head"><div><p class="aether-overline">MISSION LIST / 02</p><h3 id="aether-tasks-title">Задачи</h3></div><span class="aether-counter" data-task-count>00 / 00</span></div>',
    '      <form class="aether-add-form aether-task-form" data-aether-task-form>',
    '        <label class="aether-field-label" for="aether-task-name">Добавить задачу</label>',
    '        <div class="aether-input-row"><input id="aether-task-name" name="task" type="text" maxlength="180" placeholder="Новая задача..." autocomplete="off" data-task-name required><button class="aether-button aether-button-primary" type="submit">Добавить</button></div>',
    '      </form>',
    '      <div class="aether-task-list" data-task-list aria-live="polite"></div>',
    '      <div class="aether-task-actions"><button type="button" class="aether-text-button" data-aether-action="complete-next">Отметить следующую</button><button type="button" class="aether-text-button" data-aether-action="clear-completed">Убрать выполненные</button></div>',
    '    </section>',
    '    <section class="aether-panel aether-summary-panel" aria-labelledby="aether-summary-title">',
    '      <div class="aether-panel-head"><div><p class="aether-overline">STATUS / 03</p><h3 id="aether-summary-title">Сводка состояния</h3></div><span class="aether-counter" data-arch-code>CABLE-26</span></div>',
    '      <div class="aether-progress-card">',
    '        <div class="aether-progress-heading"><span>Выполнение задач</span><strong data-progress-pct>0%</strong></div>',
    '        <div class="aether-segments" data-progress-segments role="img" aria-label="Прогресс выполнения задач"></div>',
    '        <div class="aether-progress-foot"><span data-progress-count>0 из 3</span><span>LOCAL TRACKER</span></div>',
    '      </div>',
    '      <p class="aether-archetype-summary" data-arch-summary></p>',
    '      <div class="aether-status-grid"><div><span>PROFILE</span><strong data-profile-name>CABLE</strong></div><div><span>STORAGE</span><strong>LOCAL</strong></div></div>',
    '      <div class="aether-system-note"><span class="aether-status-dot"></span><span>GPS, телеметрия устройств и системные действия не подключены.</span></div>',
    '    </section>',
    '  </div>',
    '  <footer class="aether-footer"><span data-aether-status role="status" aria-live="polite">Готово к работе · данные хранятся локально</span><span>AETHER-WIN03 / BUILD 1.0</span></footer>',
    '</section>'
  ].join("");
}

export function initializeAetherWin03Panel(owner) {
  if (!owner || typeof owner.querySelector !== "function") return false;
  const root = owner.matches && owner.matches("[data-aether-root]")
    ? owner
    : owner.querySelector("[data-aether-root]");
  if (!root || root.dataset.aetherInitialized === "true") return false;

  root.dataset.aetherInitialized = "true";
  let state = loadState();

  const status = root.querySelector("[data-aether-status]");
  const taskList = root.querySelector("[data-task-list]");
  const routeList = root.querySelector("[data-route-list]");
  const routeNote = root.querySelector("[data-route-note]");
  const progressSegments = root.querySelector("[data-progress-segments]");

  function announce(message) {
    if (status) status.textContent = message;
  }

  function persist(message) {
    if (saveState(state)) announce(message);
    else announce("Изменения видны, но локальное хранилище недоступно.");
  }

  function renderThemeAndProfile() {
    const profile = ARCHETYPES[state.archetype];
    root.dataset.theme = state.theme;
    root.dataset.archetype = state.archetype;
    root.dataset.layout = state.compact ? "compact" : "desktop";

    const themeButton = root.querySelector('[data-aether-action="theme-toggle"]');
    if (themeButton) {
      themeButton.textContent = state.theme === "dark" ? "MORA LIGHT" : "MORA DARK";
      themeButton.setAttribute("aria-label", state.theme === "dark"
        ? "Включить MORA Light · Luna"
        : "Включить MORA Dark · Spectre-K");
    }

    const compactButton = root.querySelector('[data-aether-action="compact-toggle"]');
    if (compactButton) {
      compactButton.textContent = state.compact ? "DESKTOP VIEW" : "КПК / COMPACT";
      compactButton.setAttribute("aria-pressed", String(state.compact));
    }

    root.querySelectorAll("[data-aether-archetype]").forEach((button) => {
      const active = button.dataset.aetherArchetype === state.archetype;
      button.classList.toggle("is-active", active);
      button.setAttribute("aria-pressed", String(active));
    });

    const code = root.querySelector("[data-arch-code]");
    const summary = root.querySelector("[data-arch-summary]");
    const profileName = root.querySelector("[data-profile-name]");
    if (code) code.textContent = profile.code;
    if (summary) summary.textContent = profile.summary;
    if (profileName) profileName.textContent = state.archetype.toUpperCase();
  }

  function renderRoutes() {
    routeList.replaceChildren();
    const count = root.querySelector("[data-route-count]");
    if (count) count.textContent = String(state.routes.length).padStart(2, "0") + " NODES";

    state.routes.forEach((route, index) => {
      const button = makeElement("button", "aether-route-item");
      button.type = "button";
      button.dataset.routeIndex = String(index);
      button.setAttribute("aria-pressed", String(index === state.selectedRoute));

      const number = makeElement("span", "aether-route-number", String(index + 1).padStart(2, "0"));
      const copy = makeElement("span", "aether-route-copy");
      const name = makeElement("strong", "", route.text);
      const meta = makeElement("small", "", "MANUAL NODE");
      copy.append(name, meta);
      const marker = makeElement("span", "aether-route-marker", index === state.selectedRoute ? "●" : "○");
      button.append(number, copy, marker);
      routeList.append(button);
    });

    const selected = state.routes[state.selectedRoute];
    routeNote.textContent = selected
      ? selected.note || "Для этой точки пока нет заметки."
      : "Добавьте первый маршрутный узел.";
  }

  function renderTasks() {
    taskList.replaceChildren();
    state.tasks.forEach((task) => {
      const row = makeElement("div", "aether-task-item" + (task.done ? " is-done" : ""));
      const toggle = makeElement("button", "aether-task-toggle", task.done ? "✓" : "○");
      toggle.type = "button";
      toggle.dataset.taskToggle = task.id;
      toggle.setAttribute("role", "checkbox");
      toggle.setAttribute("aria-checked", String(task.done));
      toggle.setAttribute("aria-label", (task.done ? "Вернуть задачу: " : "Выполнить задачу: ") + task.text);

      const text = makeElement("span", "aether-task-text", task.text);
      const remove = makeElement("button", "aether-task-remove", "×");
      remove.type = "button";
      remove.dataset.taskRemove = task.id;
      remove.setAttribute("aria-label", "Удалить задачу: " + task.text);
      row.append(toggle, text, remove);
      taskList.append(row);
    });

    const completed = state.tasks.filter((task) => task.done).length;
    const total = state.tasks.length;
    const percent = total ? Math.round((completed / total) * 100) : 0;
    const count = root.querySelector("[data-task-count]");
    const pct = root.querySelector("[data-progress-pct]");
    const progressCount = root.querySelector("[data-progress-count]");
    if (count) count.textContent = String(completed).padStart(2, "0") + " / " + String(total).padStart(2, "0");
    if (pct) pct.textContent = percent + "%";
    if (progressCount) progressCount.textContent = completed + " из " + total;

    progressSegments.replaceChildren();
    const filledSegments = Math.ceil(percent / 10);
    for (let index = 0; index < 10; index += 1) {
      const classes = ["aether-segment"];
      if (index < filledSegments) classes.push("is-filled");
      if (filledSegments > 0 && index === filledSegments - 1) classes.push("is-current");
      const segment = makeElement("span", classes.join(" "));
      segment.setAttribute("aria-hidden", "true");
      progressSegments.append(segment);
    }
    progressSegments.setAttribute("aria-label", "Выполнено задач: " + completed + " из " + total + " (" + percent + "%)");
  }

  function renderAll() {
    renderThemeAndProfile();
    renderRoutes();
    renderTasks();
  }

  root.addEventListener("click", (event) => {
    const target = event.target;
    if (!target || typeof target.closest !== "function") return;

    const archetypeButton = target.closest("[data-aether-archetype]");
    if (archetypeButton && root.contains(archetypeButton)) {
      const key = archetypeButton.dataset.aetherArchetype;
      if (!Object.prototype.hasOwnProperty.call(ARCHETYPES, key)) return;
      state.archetype = key;
      renderAll();
      persist("Профиль: " + ARCHETYPES[key].code);
      return;
    }

    const routeButton = target.closest("[data-route-index]");
    if (routeButton && root.contains(routeButton)) {
      const index = Number(routeButton.dataset.routeIndex);
      if (!Number.isInteger(index) || index < 0 || index >= state.routes.length) return;
      state.selectedRoute = index;
      renderRoutes();
      persist("Выбрана точка: " + state.routes[index].text);
      return;
    }

    const removeTaskButton = target.closest("[data-task-remove]");
    if (removeTaskButton && root.contains(removeTaskButton)) {
      const id = removeTaskButton.dataset.taskRemove;
      const task = state.tasks.find((item) => item.id === id);
      if (!task) return;
      state.tasks = state.tasks.filter((item) => item.id !== id);
      renderTasks();
      persist("Задача удалена: " + task.text);
      return;
    }

    const taskButton = target.closest("[data-task-toggle]");
    if (taskButton && root.contains(taskButton)) {
      const task = state.tasks.find((item) => item.id === taskButton.dataset.taskToggle);
      if (!task) return;
      task.done = !task.done;
      renderTasks();
      persist(task.done ? "Выполнено: " + task.text : "Снова открыта: " + task.text);
      return;
    }

    const actionButton = target.closest("[data-aether-action]");
    if (!actionButton || !root.contains(actionButton)) return;
    switch (actionButton.dataset.aetherAction) {
      case "theme-toggle":
        state.theme = state.theme === "dark" ? "light" : "dark";
        renderThemeAndProfile();
        persist(state.theme === "light" ? "Включена MORA Light · Luna" : "Включена MORA Dark · Spectre-K");
        break;
      case "compact-toggle":
        state.compact = !state.compact;
        renderThemeAndProfile();
        persist(state.compact ? "Компактная раскладка КПК включена" : "Раскладка Desktop включена");
        break;
      case "complete-next": {
        const next = state.tasks.find((task) => !task.done);
        if (!next) {
          announce("Нет незавершённых задач.");
          break;
        }
        next.done = true;
        renderTasks();
        persist("Отмечено: " + next.text);
        break;
      }
      case "clear-completed": {
        const before = state.tasks.length;
        state.tasks = state.tasks.filter((task) => !task.done);
        renderTasks();
        persist(before === state.tasks.length ? "Нет выполненных задач для удаления." : "Выполненные задачи удалены.");
        break;
      }
      default:
        break;
    }
  });

  root.addEventListener("submit", (event) => {
    const form = event.target;
    if (!form || typeof form.matches !== "function") return;
    event.preventDefault();

    if (form.matches("[data-aether-task-form]")) {
      const input = form.querySelector("[data-task-name]");
      const value = cleanText(input ? input.value : "", 180);
      if (!value) {
        announce("Введите название задачи.");
        return;
      }
      if (state.tasks.length >= MAX_TASKS) {
        announce("Достигнут предел: 100 задач.");
        return;
      }
      state.tasks.unshift({ id: makeId("task"), text: value, done: false });
      input.value = "";
      renderTasks();
      persist("Добавлена задача: " + value);
      input.focus();
      return;
    }

    if (form.matches("[data-aether-route-form]")) {
      const nameInput = form.querySelector("[data-route-name]");
      const noteInput = form.querySelector("[data-route-note-input]");
      const name = cleanText(nameInput ? nameInput.value : "", 100);
      const note = cleanText(noteInput ? noteInput.value : "", 500);
      if (!name) {
        announce("Введите название маршрутного узла.");
        return;
      }
      if (state.routes.length >= MAX_ROUTES) {
        announce("Достигнут предел: 32 маршрутных узла.");
        return;
      }
      state.routes.push({ id: makeId("route"), text: name, note });
      state.selectedRoute = state.routes.length - 1;
      nameInput.value = "";
      if (noteInput) noteInput.value = "";
      renderRoutes();
      persist("Добавлен узел: " + name);
      nameInput.focus();
    }
  });

  renderAll();
  announce("Готово к работе · данные хранятся локально");
  return true;
}
