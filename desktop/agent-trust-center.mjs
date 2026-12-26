/**
 * Mora Agent Trust Center — local preview controls.
 *
 * This module records human review decisions in browser storage. It does not
 * connect to the native Capability Broker, grant OS capabilities or execute work.
 */

export const STORAGE_KEY = "dak.mora.agent-trust.v1";
export const MAX_REQUESTS = 60;
export const MAX_EVENTS = 100;

export const POLICY_DEFINITIONS = Object.freeze([
  Object.freeze({
    id: "workspace.read",
    label: "Чтение выбранных файлов",
    description: "Только явно выбранная область рабочего пространства.",
    risk: "Низкий",
    defaultPolicy: "ask",
    allowed: Object.freeze(["allow", "ask", "deny"])
  }),
  Object.freeze({
    id: "network.connect",
    label: "Сетевые подключения",
    description: "Внешние API, удалённые сервисы и передача данных.",
    risk: "Средний",
    defaultPolicy: "ask",
    allowed: Object.freeze(["ask", "deny"])
  }),
  Object.freeze({
    id: "process.launch",
    label: "Запуск внешних процессов",
    description: "Команды, дочерние процессы и исполняемые файлы.",
    risk: "Высокий",
    defaultPolicy: "deny",
    allowed: Object.freeze(["ask", "deny"])
  }),
  Object.freeze({
    id: "system.write",
    label: "Изменение системы и пакетов",
    description: "Настройки ОС, драйверы, службы и установленные пакеты.",
    risk: "Критический",
    defaultPolicy: "deny",
    allowed: Object.freeze(["deny"])
  })
]);

const POLICY_BY_ID = new Map(POLICY_DEFINITIONS.map((item) => [item.id, item]));
const POLICY_LABELS = Object.freeze({
  allow: "Разрешено в профиле",
  ask: "Всегда спрашивать",
  deny: "Запрещено"
});
const STATUS_LABELS = Object.freeze({
  pending: "Ожидает решения",
  approved_preview: "Одобрено · preview",
  denied_preview: "Отклонено"
});

function cleanText(value, limit) {
  return typeof value === "string" ? value.trim().slice(0, limit) : "";
}

function validTimestamp(value) {
  if (typeof value !== "string" || value.length > 40) return "";
  return Number.isFinite(Date.parse(value)) ? value : "";
}

function newId() {
  try {
    if (globalThis.crypto && typeof globalThis.crypto.randomUUID === "function") {
      return globalThis.crypto.randomUUID();
    }
  } catch (_) {
    // The local preview can still use a bounded, non-security identifier.
  }
  return "req-" + Date.now().toString(36) + "-" + Math.random().toString(36).slice(2, 10);
}

function makeEvent(kind, title, detail, at) {
  return {
    id: newId(),
    kind: cleanText(kind, 40),
    title: cleanText(title, 100),
    detail: cleanText(detail, 220),
    at: validTimestamp(at) || new Date().toISOString()
  };
}

export function createDefaultState() {
  const policies = {};
  for (const definition of POLICY_DEFINITIONS) {
    policies[definition.id] = definition.defaultPolicy;
  }
  return {
    schema: STORAGE_KEY,
    revision: 1,
    policies,
    requests: [],
    events: []
  };
}

export function normalizeState(raw) {
  const defaults = createDefaultState();
  if (!raw || typeof raw !== "object" || raw.schema !== STORAGE_KEY) return defaults;

  for (const definition of POLICY_DEFINITIONS) {
    const proposed = raw.policies && raw.policies[definition.id];
    defaults.policies[definition.id] = definition.allowed.includes(proposed)
      ? proposed
      : definition.defaultPolicy;
  }

  if (Array.isArray(raw.requests)) {
    defaults.requests = raw.requests.slice(-MAX_REQUESTS).flatMap((item) => {
      if (!item || typeof item !== "object") return [];
      const id = cleanText(item.id, 80);
      const title = cleanText(item.title, 100);
      const capability = POLICY_BY_ID.has(item.capability) ? item.capability : "";
      const status = Object.hasOwn(STATUS_LABELS, item.status) ? item.status : "";
      if (!id || !title || !capability || !status) return [];
      return [{
        id,
        title,
        capability,
        scope: cleanText(item.scope, 100) || "Локальная сессия",
        reason: cleanText(item.reason, 220),
        createdAt: validTimestamp(item.createdAt) || new Date(0).toISOString(),
        status,
        decisionAt: validTimestamp(item.decisionAt)
      }];
    });
  }

  if (Array.isArray(raw.events)) {
    defaults.events = raw.events.slice(-MAX_EVENTS).flatMap((item) => {
      if (!item || typeof item !== "object") return [];
      const id = cleanText(item.id, 80);
      const title = cleanText(item.title, 100);
      const kind = cleanText(item.kind, 40);
      if (!id || !title || !kind) return [];
      return [{
        id,
        kind,
        title,
        detail: cleanText(item.detail, 220),
        at: validTimestamp(item.at) || new Date(0).toISOString()
      }];
    });
  }

  defaults.revision = Number.isInteger(raw.revision) && raw.revision > 0
    ? Math.min(raw.revision, 1_000_000_000)
    : 1;
  return defaults;
}

function withEvent(state, event) {
  return {
    ...state,
    revision: state.revision + 1,
    events: state.events.concat(event).slice(-MAX_EVENTS)
  };
}

export function createRequest(state, input, options = {}) {
  const current = normalizeState(state);
  const title = cleanText(input && input.title, 100);
  const capability = input && input.capability;
  const scope = cleanText(input && input.scope, 100);
  const reason = cleanText(input && input.reason, 220);

  if (title.length < 3) throw new RangeError("Укажите действие длиной не менее 3 символов.");
  if (!POLICY_BY_ID.has(capability)) throw new RangeError("Неизвестная категория доступа.");
  if (scope.length < 2) throw new RangeError("Укажите конкретную область действия.");

  const at = validTimestamp(options.at) || new Date().toISOString();
  const id = cleanText(options.id, 80) || newId();
  if (current.requests.some((item) => item.id === id)) {
    throw new Error("Запрос с таким идентификатором уже существует.");
  }

  const request = {
    id,
    title,
    capability,
    scope,
    reason,
    createdAt: at,
    status: "pending",
    decisionAt: ""
  };

  const next = {
    ...current,
    requests: current.requests.concat(request).slice(-MAX_REQUESTS)
  };
  return withEvent(next, makeEvent(
    "request.created",
    "Создан запрос на проверку",
    title + " · " + POLICY_BY_ID.get(capability).label,
    at
  ));
}

export function resolveRequest(state, requestId, decision, at = new Date().toISOString()) {
  const current = normalizeState(state);
  if (decision !== "approve" && decision !== "deny") {
    throw new RangeError("Решение должно быть approve или deny.");
  }

  const index = current.requests.findIndex((item) => item.id === requestId);
  if (index < 0 || current.requests[index].status !== "pending") {
    throw new Error("Запрос не найден или уже рассмотрен.");
  }

  const request = current.requests[index];
  if (decision === "approve" && current.policies[request.capability] === "deny") {
    throw new Error("Текущая политика запрещает этот запрос.");
  }

  const timestamp = validTimestamp(at) || new Date().toISOString();
  const status = decision === "approve" ? "approved_preview" : "denied_preview";
  const requests = current.requests.slice();
  requests[index] = { ...request, status, decisionAt: timestamp };

  const next = { ...current, requests };
  return withEvent(next, makeEvent(
    decision === "approve" ? "request.approved-preview" : "request.denied",
    decision === "approve" ? "Одобрено в режиме preview" : "Запрос отклонён",
    decision === "approve"
      ? request.title + " · решение записано локально; исполнение не запускалось"
      : request.title + " · системное действие не выполнялось",
    timestamp
  ));
}

export function updatePolicy(state, capability, value, at = new Date().toISOString()) {
  const current = normalizeState(state);
  const definition = POLICY_BY_ID.get(capability);
  if (!definition || !definition.allowed.includes(value)) {
    throw new RangeError("Недопустимое значение политики доступа.");
  }
  if (current.policies[capability] === value) return current;

  const next = {
    ...current,
    policies: { ...current.policies, [capability]: value }
  };
  return withEvent(next, makeEvent(
    "policy.changed",
    "Изменена политика preview",
    definition.label + " · " + POLICY_LABELS[value],
    at
  ));
}

function loadState() {
  try {
    const raw = window.localStorage.getItem(STORAGE_KEY);
    return normalizeState(raw ? JSON.parse(raw) : null);
  } catch (_) {
    return createDefaultState();
  }
}

function saveState(state) {
  try {
    window.localStorage.setItem(STORAGE_KEY, JSON.stringify(state));
    return true;
  } catch (_) {
    return false;
  }
}

function element(doc, tag, className, text) {
  const node = doc.createElement(tag);
  if (className) node.className = className;
  if (text !== undefined) node.textContent = text;
  return node;
}

function makeButton(doc, text, className, attributes = {}) {
  const button = element(doc, "button", className || "atc-button", text);
  button.type = "button";
  for (const [name, value] of Object.entries(attributes)) {
    if (value !== undefined && value !== null) button.setAttribute(name, String(value));
  }
  return button;
}

function makeTag(doc, text, className = "") {
  return element(doc, "span", "atc-tag" + (className ? " " + className : ""), text);
}

function formatTime(value) {
  const date = new Date(value);
  if (!Number.isFinite(date.getTime())) return "Время не указано";
  return new Intl.DateTimeFormat("ru-RU", {
    day: "2-digit",
    month: "short",
    hour: "2-digit",
    minute: "2-digit"
  }).format(date);
}

export function mount(root, options = {}) {
  if (!root || typeof root.replaceChildren !== "function") {
    throw new TypeError("Agent Trust Center requires a DOM mount element.");
  }

  const doc = root.ownerDocument;
  const notify = typeof options.notify === "function" ? options.notify : () => {};
  let state = loadState();
  let activeTab = "overview";
  let composerOpen = false;
  let disposed = false;

  function persist() {
    const saved = saveState(state);
    if (!saved) notify("Локальное хранилище недоступно: изменения останутся только в текущем сеансе.");
  }

  function sectionHeading(kicker, title, description, action) {
    const head = element(doc, "header", "atc-section-head");
    const copy = element(doc, "div");
    copy.append(
      element(doc, "span", "atc-eyebrow", kicker),
      element(doc, "h3", "", title),
      element(doc, "p", "", description)
    );
    head.append(copy);
    if (action) head.append(action);
    return head;
  }

  function metric(label, value, note) {
    const node = element(doc, "article", "atc-metric");
    node.append(
      element(doc, "span", "", label),
      element(doc, "strong", "", String(value)),
      element(doc, "small", "", note)
    );
    return node;
  }

  function renderRequestCard(request) {
    const definition = POLICY_BY_ID.get(request.capability);
    const card = element(doc, "article", "atc-request");
    const top = element(doc, "div", "atc-request-top");
    const copy = element(doc, "div", "atc-request-copy");
    const status = makeTag(
      doc,
      STATUS_LABELS[request.status],
      request.status === "pending" ? "pending" : request.status === "approved_preview" ? "approved" : "denied"
    );
    copy.append(
      element(doc, "h4", "", request.title),
      element(doc, "p", "", request.reason || "Причина не указана.")
    );
    top.append(copy, status);

    const meta = element(doc, "div", "atc-request-meta");
    meta.append(
      makeTag(doc, definition.label),
      makeTag(doc, "Область: " + request.scope),
      element(doc, "time", "", formatTime(request.createdAt))
    );
    card.append(top, meta);

    if (request.status === "pending") {
      const actions = element(doc, "div", "atc-request-actions");
      const approve = makeButton(doc, "Одобрить · только preview", "atc-button atc-button-primary", {
        "data-decision": "approve",
        "data-request-id": request.id
      });
      const deny = makeButton(doc, "Отклонить", "atc-button atc-button-quiet", {
        "data-decision": "deny",
        "data-request-id": request.id
      });
      if (state.policies[request.capability] === "deny") {
        approve.disabled = true;
        approve.title = "Запрос запрещён текущей политикой.";
      }
      actions.append(approve, deny);
      card.append(actions);
    } else {
      card.append(element(
        doc,
        "p",
        "atc-decision-note",
        request.status === "approved_preview"
          ? "Решение записано в локальном журнале. Оно не выдало системные права и не запустило действие."
          : "Запрос закрыт без выполнения системного действия."
      ));
    }
    return card;
  }

  function renderComposer() {
    const form = element(doc, "form", "atc-composer");
    form.noValidate = false;

    const actionInput = element(doc, "input", "");
    actionInput.type = "text";
    actionInput.name = "title";
    actionInput.required = true;
    actionInput.minLength = 3;
    actionInput.maxLength = 100;
    actionInput.placeholder = "Например: прочитать выбранный manifest";
    actionInput.autocomplete = "off";

    const capabilitySelect = element(doc, "select", "");
    capabilitySelect.name = "capability";
    capabilitySelect.required = true;
    for (const definition of POLICY_DEFINITIONS) {
      const option = element(doc, "option", "", definition.label);
      option.value = definition.id;
      capabilitySelect.append(option);
    }

    const scopeInput = element(doc, "input", "");
    scopeInput.type = "text";
    scopeInput.name = "scope";
    scopeInput.required = true;
    scopeInput.minLength = 2;
    scopeInput.maxLength = 100;
    scopeInput.value = "Выбранная область preview";

    const reasonInput = element(doc, "textarea", "");
    reasonInput.name = "reason";
    reasonInput.maxLength = 220;
    reasonInput.rows = 2;
    reasonInput.placeholder = "Зачем нужен запрос (необязательно)";

    function field(labelText, control) {
      const fieldNode = element(doc, "label", "atc-field");
      fieldNode.append(element(doc, "span", "", labelText), control);
      return fieldNode;
    }

    form.append(
      field("Действие", actionInput),
      field("Категория доступа", capabilitySelect),
      field("Область", scopeInput),
      field("Обоснование", reasonInput)
    );
    const footer = element(doc, "div", "atc-composer-actions");
    footer.append(
      makeButton(doc, "Создать локальный запрос", "atc-button atc-button-primary", { type: "submit" }),
      makeButton(doc, "Закрыть", "atc-button atc-button-quiet", { "data-close-composer": "true" })
    );
    form.append(footer);
    return form;
  }

  function renderOverview() {
    const pending = state.requests.filter((item) => item.status === "pending").length;
    const section = element(doc, "section", "atc-view");
    const hero = element(doc, "div", "atc-hero");
    const heroCopy = element(doc, "div", "atc-hero-copy");
    heroCopy.append(
      element(doc, "span", "atc-eyebrow", "MORA / AGENT TRUST"),
      element(doc, "h2", "", "Агенты работают. Контроль остаётся у человека."),
      element(doc, "p", "", "Проверяйте запрашиваемые возможности, ограничивайте область доступа и сохраняйте понятную историю решений.")
    );
    heroCopy.append(makeButton(doc, "＋ Новый запрос", "atc-button atc-button-primary", { "data-open-composer": "true" }));
    const stats = element(doc, "div", "atc-metrics");
    stats.append(
      metric("Подключённые агенты", "0", "Нативный runtime не подключён"),
      metric("Ожидают решения", pending, "Локальные запросы preview"),
      metric("Записей журнала", state.events.length, "События этого браузера")
    );
    hero.append(heroCopy, stats);
    section.append(hero);

    const boundary = element(doc, "aside", "atc-boundary");
    boundary.setAttribute("role", "note");
    boundary.append(
      element(doc, "strong", "", "Граница безопасности"),
      element(doc, "p", "", "Это локальный preview Mora. Политики и решения хранятся в браузере; они не связаны с Capability Broker или Capability Ledger DAK, не выдают системные полномочия и не запускают команды.")
    );
    section.append(boundary);

    const grid = element(doc, "div", "atc-overview-grid");
    const policyPanel = element(doc, "article", "atc-panel");
    policyPanel.append(
      sectionHeading("ACCESS SURFACE", "Границы доступа", "Стартовый профиль закрывает привилегированные действия.")
    );
    for (const definition of POLICY_DEFINITIONS) {
      const row = element(doc, "div", "atc-policy-row");
      const copy = element(doc, "div");
      copy.append(element(doc, "strong", "", definition.label), element(doc, "small", "", definition.risk + " риск"));
      row.append(copy, makeTag(doc, POLICY_LABELS[state.policies[definition.id]], state.policies[definition.id]));
      policyPanel.append(row);
    }

    const profilesPanel = element(doc, "article", "atc-panel");
    profilesPanel.append(
      sectionHeading("AGENT PROFILES", "Роли для подключения", "Это шаблоны профилей, а не работающие или подключённые агенты.")
    );
    const roles = [
      ["Workspace Reader", "Чтение только выбранной области.", "READ ONLY"],
      ["Build Sentinel", "Сводка CI и статусов сборки.", "CI REVIEW"],
      ["Mora Companion", "Контекст оболочки и справка.", "SHELL HELP"]
    ];
    for (const role of roles) {
      const row = element(doc, "div", "atc-role-row");
      const mark = element(doc, "span", "atc-role-mark", role[0].slice(0, 1));
      const copy = element(doc, "div");
      copy.append(element(doc, "strong", "", role[0]), element(doc, "small", "", role[1]));
      row.append(mark, copy, makeTag(doc, role[2]));
      profilesPanel.append(row);
    }
    grid.append(policyPanel, profilesPanel);
    section.append(grid);
    return section;
  }

  function renderRequests() {
    const section = element(doc, "section", "atc-view");
    const pending = state.requests.filter((item) => item.status === "pending").length;
    const addButton = makeButton(doc, "＋ Добавить запрос", "atc-button atc-button-primary", { "data-open-composer": "true" });
    section.append(sectionHeading(
      "REQUEST INBOX",
      "Очередь подтверждений",
      "Каждая заявка остаётся записью preview; решение не запускает её полезную нагрузку.",
      addButton
    ));
    if (composerOpen) section.append(renderComposer());

    const list = element(doc, "div", "atc-request-list");
    if (state.requests.length === 0) {
      const empty = element(doc, "div", "atc-empty");
      empty.append(
        element(doc, "strong", "", "Очередь пока пуста"),
        element(doc, "p", "", "Создайте тестовый запрос, чтобы проверить процесс подтверждения и локальный журнал.")
      );
      empty.append(makeButton(doc, "Создать тестовый запрос", "atc-button atc-button-primary", { "data-open-composer": "true" }));
      list.append(empty);
    } else {
      const order = state.requests.slice().reverse();
      for (const request of order) list.append(renderRequestCard(request));
    }
    section.append(makeTag(doc, pending + " ожидают решения", pending ? "pending" : ""), list);
    return section;
  }

  function renderPolicy() {
    const section = element(doc, "section", "atc-view");
    section.append(sectionHeading(
      "POLICY MATRIX",
      "Политика возможностей",
      "Значения меняют только локальный профиль preview. Привилегированные категории нельзя перевести в безусловное разрешение."
    ));
    const list = element(doc, "div", "atc-policy-list");
    for (const definition of POLICY_DEFINITIONS) {
      const row = element(doc, "article", "atc-policy-card");
      const copy = element(doc, "div", "atc-policy-copy");
      copy.append(
        element(doc, "span", "atc-eyebrow", definition.risk.toUpperCase() + " RISK"),
        element(doc, "h4", "", definition.label),
        element(doc, "p", "", definition.description)
      );
      const control = element(doc, "div", "atc-policy-control");
      const select = element(doc, "select", "atc-select");
      select.setAttribute("aria-label", "Политика: " + definition.label);
      select.dataset.policyFor = definition.id;
      for (const value of definition.allowed) {
        const option = element(doc, "option", "", POLICY_LABELS[value]);
        option.value = value;
        option.selected = state.policies[definition.id] === value;
        select.append(option);
      }
      control.append(select);
      row.append(copy, control);
      list.append(row);
    }
    section.append(list);
    const note = element(doc, "aside", "atc-boundary");
    note.append(
      element(doc, "strong", "", "Fail-closed по умолчанию"),
      element(doc, "p", "", "Запуск процессов и изменения системы остаются запрещёнными. Изменение этих значений в preview не меняет права ядра, сервисов или установленных приложений.")
    );
    section.append(note);
    return section;
  }

  function renderJournal() {
    const section = element(doc, "section", "atc-view");
    const clear = makeButton(doc, "Очистить журнал", "atc-button atc-button-quiet", {
      "data-clear-journal": "true",
      disabled: state.events.length === 0
    });
    section.append(sectionHeading(
      "DECISION JOURNAL",
      "История решений",
      "Журнал фиксирует создание запросов, изменения preview-политик и ответы оператора.",
      clear
    ));
    const list = element(doc, "div", "atc-event-list");
    if (!state.events.length) {
      list.append(element(doc, "div", "atc-empty", "Пока нет событий. Новые записи появятся после первого изменения."));
    } else {
      for (const event of state.events.slice().reverse()) {
        const row = element(doc, "article", "atc-event-row");
        const marker = element(doc, "span", "atc-event-marker", "•");
        const copy = element(doc, "div");
        copy.append(
          element(doc, "strong", "", event.title),
          element(doc, "p", "", event.detail),
          element(doc, "time", "", formatTime(event.at))
        );
        row.append(marker, copy);
        list.append(row);
      }
    }
    section.append(list);
    return section;
  }

  function render() {
    if (disposed) return;
    const frame = element(doc, "div", "atc");
    const header = element(doc, "header", "atc-topline");
    const brand = element(doc, "div", "atc-brand");
    brand.append(
      element(doc, "span", "atc-brand-mark", "M"),
      element(doc, "span", "", "MORA"),
      makeTag(doc, "LOCAL PREVIEW")
    );
    header.append(brand, element(doc, "span", "atc-contract", "DAK · AGENT TRUST V1"));

    const tabs = element(doc, "nav", "atc-tabs");
    tabs.setAttribute("aria-label", "Разделы Agent Trust Center");
    const tabNames = [
      ["overview", "Обзор"],
      ["requests", "Запросы"],
      ["policy", "Политика"],
      ["journal", "Журнал"]
    ];
    for (const item of tabNames) {
      const tab = makeButton(doc, item[1], "atc-tab" + (activeTab === item[0] ? " active" : ""), {
        "data-tab": item[0],
        "aria-current": activeTab === item[0] ? "page" : null
      });
      tabs.append(tab);
    }
    frame.append(header, tabs);
    frame.append(
      activeTab === "overview" ? renderOverview()
        : activeTab === "requests" ? renderRequests()
          : activeTab === "policy" ? renderPolicy()
            : renderJournal()
    );

    const footer = element(doc, "footer", "atc-footer");
    footer.append(
      element(doc, "span", "", "NO NATIVE EXECUTION · NO NETWORK · LOCAL STORAGE ONLY"),
      element(doc, "span", "", "DAK CAPABILITY BROKER REMAINS AUTHORITATIVE")
    );
    frame.append(footer);
    root.replaceChildren(frame);
  }

  function onClick(event) {
    const button = event.target.closest("button");
    if (!button || !root.contains(button)) return;

    if (button.dataset.tab) {
      activeTab = button.dataset.tab;
      composerOpen = false;
      render();
      return;
    }
    if (button.dataset.openComposer) {
      activeTab = "requests";
      composerOpen = true;
      render();
      root.querySelector("input[name='title']")?.focus();
      return;
    }
    if (button.dataset.closeComposer) {
      composerOpen = false;
      render();
      return;
    }
    if (button.dataset.clearJournal) {
      state = { ...state, revision: state.revision + 1, events: [] };
      persist();
      render();
      notify("Локальный журнал очищен.");
      return;
    }
    if (button.dataset.decision) {
      try {
        state = resolveRequest(state, button.dataset.requestId, button.dataset.decision);
        persist();
        render();
        notify(button.dataset.decision === "approve"
          ? "Решение записано. Системное действие не запускалось."
          : "Запрос отклонён. Системное действие не выполнялось.");
      } catch (error) {
        notify(error instanceof Error ? error.message : "Не удалось обработать запрос.");
      }
    }
  }

  function onChange(event) {
    const select = event.target.closest("select[data-policy-for]");
    if (!select || !root.contains(select)) return;
    try {
      state = updatePolicy(state, select.dataset.policyFor, select.value);
      persist();
      render();
      notify("Политика preview обновлена.");
    } catch (error) {
      notify(error instanceof Error ? error.message : "Недопустимая политика.");
      render();
    }
  }

  function onSubmit(event) {
    const form = event.target.closest("form.atc-composer");
    if (!form || !root.contains(form)) return;
    event.preventDefault();
    const values = new FormData(form);
    try {
      state = createRequest(state, {
        title: values.get("title"),
        capability: values.get("capability"),
        scope: values.get("scope"),
        reason: values.get("reason")
      });
      persist();
      composerOpen = false;
      render();
      notify("Тестовый запрос добавлен в локальную очередь.");
    } catch (error) {
      notify(error instanceof Error ? error.message : "Не удалось создать запрос.");
    }
  }

  root.addEventListener("click", onClick);
  root.addEventListener("change", onChange);
  root.addEventListener("submit", onSubmit);
  render();

  return function dispose() {
    if (disposed) return;
    disposed = true;
    root.removeEventListener("click", onClick);
    root.removeEventListener("change", onChange);
    root.removeEventListener("submit", onSubmit);
    root.replaceChildren();
  };
}
