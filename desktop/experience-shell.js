/**
 * DAK Experience Shell — local interaction primitives.
 *
 * This module supplies deterministic, host-neutral contracts for reversible UI
 * state, preview-first intents and privacy-safe semantic snapshots. It does not
 * execute shell commands, access sensors, or perform privileged OS operations.
 */

export const EXPERIENCE_SHELL_VERSION = 1;
export const MAX_JOURNAL_ENTRIES = 64;
export const MAX_INTENT_STEPS = 8;
export const SNAPSHOT_SCHEMA = "dak.semantic-workspace-snapshot.v1";

const THEMES = new Set(["dark", "light"]);
const APP_NAMES = new Set([
  "Обзор", "Файлы", "Новости", "Приложения", "Система", "Настройки",
  "Pytyliki", "Reaper", "OPlague", "VentuSample", "Kaskad", "Cockos", "Kavun", "Ka-bon", "Gloverty", "Po", "Illidia", "Unify",
]);

export function normalizeUiState(state = {}) {
  const brightness = Number.isFinite(state.brightness)
    ? Math.round(Math.min(100, Math.max(20, state.brightness)))
    : 100;
  const activeApp = typeof state.activeApp === "string" && state.activeApp.length <= 80
    ? state.activeApp
    : "Обзор";
  return Object.freeze({
    theme: THEMES.has(state.theme) ? state.theme : "dark",
    reducedMotion: state.reducedMotion === true,
    ecoMode: state.ecoMode === true,
    brightness,
    activeApp: APP_NAMES.has(activeApp) ? activeApp : "Обзор",
  });
}

export class UndoJournal {
  #undo = [];
  #redo = [];
  #limit;

  constructor(limit = MAX_JOURNAL_ENTRIES) {
    if (!Number.isInteger(limit) || limit < 1 || limit > MAX_JOURNAL_ENTRIES) {
      throw new RangeError("journal limit must be between 1 and 64");
    }
    this.#limit = limit;
  }

  record(entry) {
    if (!entry || typeof entry.undo !== "function" || typeof entry.redo !== "function") {
      throw new TypeError("journal entry requires undo and redo callbacks");
    }
    this.#undo.push(Object.freeze({
      label: String(entry.label || "Изменение").slice(0, 120),
      undo: entry.undo,
      redo: entry.redo,
    }));
    if (this.#undo.length > this.#limit) this.#undo.shift();
    this.#redo.length = 0;
    return this.status();
  }

  undo() {
    const entry = this.#undo.pop();
    if (!entry) return { applied: false, reason: "empty", ...this.status() };
    try {
      entry.undo();
      this.#redo.push(entry);
      return { applied: true, label: entry.label, ...this.status() };
    } catch (error) {
      this.#undo.push(entry);
      throw error;
    }
  }

  redo() {
    const entry = this.#redo.pop();
    if (!entry) return { applied: false, reason: "empty", ...this.status() };
    try {
      entry.redo();
      this.#undo.push(entry);
      return { applied: true, label: entry.label, ...this.status() };
    } catch (error) {
      this.#redo.push(entry);
      throw error;
    }
  }

  clear() {
    this.#undo.length = 0;
    this.#redo.length = 0;
  }

  status() {
    return Object.freeze({
      canUndo: this.#undo.length > 0,
      canRedo: this.#redo.length > 0,
      undoDepth: this.#undo.length,
      redoDepth: this.#redo.length,
    });
  }
}

export function createSemanticSnapshot({
  state,
  ownerId,
  workspaceId = "main",
  capturedAt = Date.now(),
} = {}) {
  if (typeof ownerId !== "string" || ownerId.trim().length < 1 || ownerId.length > 128) {
    throw new TypeError("a local owner identifier is required");
  }
  if (typeof workspaceId !== "string" || !/^[a-z0-9_-]{1,48}$/i.test(workspaceId)) {
    throw new TypeError("workspaceId must be a bounded local identifier");
  }
  if (!Number.isSafeInteger(capturedAt) || capturedAt < 0) {
    throw new TypeError("capturedAt must be a non-negative safe integer");
  }
  return Object.freeze({
    schema: SNAPSHOT_SCHEMA,
    version: EXPERIENCE_SHELL_VERSION,
    ownerId,
    workspaceId,
    capturedAt,
    state: normalizeUiState(state),
    scope: "local-ui-state-only",
    externalResourcesIncluded: false,
    credentialsIncluded: false,
  });
}

export function validateSemanticSnapshot(snapshot, expectedOwnerId) {
  if (!snapshot || typeof snapshot !== "object" || Array.isArray(snapshot)) return false;
  if (snapshot.schema !== SNAPSHOT_SCHEMA || snapshot.version !== EXPERIENCE_SHELL_VERSION) return false;
  if (typeof expectedOwnerId !== "string" || snapshot.ownerId !== expectedOwnerId) return false;
  if (typeof snapshot.workspaceId !== "string" || !/^[a-z0-9_-]{1,48}$/i.test(snapshot.workspaceId)) return false;
  if (!Number.isSafeInteger(snapshot.capturedAt) || snapshot.capturedAt < 0) return false;
  if (snapshot.scope !== "local-ui-state-only" || snapshot.externalResourcesIncluded !== false || snapshot.credentialsIncluded !== false) return false;
  const state = normalizeUiState(snapshot.state);
  return state.theme === snapshot.state?.theme
    && state.activeApp === snapshot.state?.activeApp
    && state.brightness === snapshot.state?.brightness
    && state.reducedMotion === snapshot.state?.reducedMotion
    && state.ecoMode === snapshot.state?.ecoMode;
}

const INTENTS = [
  {
    match: /^(сохрани|создай) (снимок|состояние)( рабоч(его|ей) пространства| сессии)?$/,
    title: "Сохранить локальный снимок",
    description: "Сохранить только тему, параметры доступности и текущий раздел оболочки",
    action: { type: "snapshot.create", reversible: false, risk: "low" },
  },
  {
    match: /^(включи|активируй) (экономичный режим|эко-режим)$/,
    title: "Включить экономичный режим",
    description: "Отключить декоративные эффекты и ограничить частоту необязательного обновления",
    action: { type: "preference.ecoMode", value: true, reversible: true, risk: "low" },
  },
  {
    match: /^(выключи|отключи) (анимации|движение)$/,
    title: "Уменьшить движение",
    description: "Отключить необязательные переходы и уважать системную настройку reduced motion",
    action: { type: "preference.reducedMotion", value: true, reversible: true, risk: "low" },
  },
  {
    match: /^переключи тему$/,
    title: "Переключить тему",
    description: "Переключить локальную светлую/тёмную тему",
    action: { type: "preference.theme.toggle", reversible: true, risk: "low" },
  },
  {
    match: /^открой (настройки|файлы|систему|приложения)$/,
    title: "Открыть раздел оболочки",
    description: "Перейти в выбранный локальный раздел",
    action: { type: "navigation.open", reversible: true, risk: "low" },
  },
];

export function buildIntentPlan(text, state, revision = 0) {
  const query = typeof text === "string" ? text.trim().toLocaleLowerCase("ru") : "";
  if (!query || query.length > 160) {
    return Object.freeze({ valid: false, reason: "query-length", steps: [] });
  }
  const match = INTENTS.find((candidate) => candidate.match.test(query));
  if (!match) {
    return Object.freeze({
      valid: false,
      reason: "unsupported-intent",
      steps: [],
      explanation: "Для этой команды нет безопасного локального обработчика. Ничего не выполнено.",
    });
  }
  if (!Number.isSafeInteger(revision) || revision < 0) {
    return Object.freeze({ valid: false, reason: "invalid-revision", steps: [] });
  }
  const action = { ...match.action };
  if (action.type === "navigation.open") {
    const target = query.replace(/^открой\s+/, "");
    action.target = ({
      "настройки": "Настройки",
      "файлы": "Файлы",
      "систему": "Система",
      "приложения": "Приложения",
    })[target];
  }
  return Object.freeze({
    valid: true,
    schema: "dak.intent-plan.v1",
    title: match.title,
    description: match.description,
    createdFromRevision: revision,
    localOnly: true,
    requiresApproval: true,
    executionMode: "preview-then-explicit-approval",
    steps: Object.freeze([Object.freeze({
      index: 1,
      action: Object.freeze(action),
      reversible: action.reversible === true,
      risk: action.risk,
    })]),
    previewState: normalizeUiState(state),
    status: "awaiting-approval",
  });
}

export function intentExecutionDecision(plan, {
  approved = false,
  currentRevision = -1,
  sameLocalSession = false,
} = {}) {
  if (!plan || plan.valid !== true || plan.schema !== "dak.intent-plan.v1") return "deny-invalid-plan";
  if (!Array.isArray(plan.steps) || plan.steps.length < 1 || plan.steps.length > MAX_INTENT_STEPS) return "deny-step-limit";
  if (plan.localOnly !== true) return "deny-nonlocal-plan";
  if (sameLocalSession !== true) return "deny-session-mismatch";
  if (plan.createdFromRevision !== currentRevision) return "deny-stale-preview";
  if (approved !== true) return "deny-user-approval";
  return "dispatch-approved-local-action";
}

export function ephemeralActionsFor(context) {
  const actions = {
    files: [
      { id: "snapshot", label: "Снимок рабочего состояния", capability: "workspace.snapshot.create" },
      { id: "privacy", label: "Проверить потоки данных", capability: "privacy.declarations.inspect" },
    ],
    settings: [
      { id: "eco", label: "Экономичный режим", capability: "ui.preference.write" },
      { id: "motion", label: "Уменьшить движение", capability: "ui.preference.write" },
    ],
    system: [
      { id: "privacy", label: "Проверить потоки данных", capability: "privacy.declarations.inspect" },
      { id: "snapshot", label: "Снимок оболочки", capability: "workspace.snapshot.create" },
    ],
    default: [
      { id: "intent", label: "Сформировать план", capability: "intent.preview" },
      { id: "snapshot", label: "Сохранить снимок", capability: "workspace.snapshot.create" },
    ],
  };
  return Object.freeze((actions[context] || actions.default).map((item) => Object.freeze({ ...item })));
}

export function adaptiveRenderProfile({ reducedMotion = false, ecoMode = false } = {}) {
  const constrained = reducedMotion === true || ecoMode === true;
  return Object.freeze({
    animation: reducedMotion === true ? "disabled" : ecoMode === true ? "essential-only" : "contextual",
    optionalFramesPerSecond: constrained ? 15 : 60,
    blur: constrained ? "minimal" : "contextual",
    glassFallback: "opaque-readable-surface",
  });
}

export function gazeIntentDecision({ optedIn = false, fixationMs = 0, confidence = 0 } = {}) {
  if (optedIn !== true) return "deny-no-consent";
  if (!Number.isFinite(fixationMs) || !Number.isFinite(confidence)) return "deny-invalid-sample";
  if (fixationMs < 700 || fixationMs > 5000) return "deny-dwell-threshold";
  if (confidence < 0.85 || confidence > 1) return "deny-low-confidence";
  return "require-independent-confirmation";
}

export function privacyFlowDecision({
  source = "",
  destination = "",
  localOnly = false,
  explicitConsent = false,
  capabilityGranted = false,
} = {}) {
  if (typeof source !== "string" || typeof destination !== "string" || !source.trim() || !destination.trim()) return "deny-invalid-flow";
  if (localOnly !== true || explicitConsent !== true || capabilityGranted !== true) return "deny-by-default";
  if (destination === "remote-network" || destination === "third-party") return "deny-external-transfer";
  return "allow-declared-local-flow";
}
