import test from "node:test";
import assert from "node:assert/strict";
import {
  UndoJournal,
  normalizeUiState,
  createSemanticSnapshot,
  validateSemanticSnapshot,
  buildIntentPlan,
  intentExecutionDecision,
  ephemeralActionsFor,
  adaptiveRenderProfile,
  gazeIntentDecision,
  privacyFlowDecision,
} from "../desktop/experience-shell.js";

test("journal provides bounded undo and redo and clears redo on new branch", () => {
  const journal = new UndoJournal(2);
  let value = 0;
  const push = (next, label) => {
    const previous = value;
    value = next;
    journal.record({ label, undo: () => { value = previous; }, redo: () => { value = next; } });
  };
  push(1, "one");
  push(2, "two");
  push(3, "three");
  assert.equal(journal.status().undoDepth, 2);
  assert.equal(journal.undo().applied, true);
  assert.equal(value, 2);
  assert.equal(journal.redo().applied, true);
  assert.equal(value, 3);
  journal.undo();
  push(9, "branch");
  assert.equal(journal.status().canRedo, false);
  assert.equal(value, 9);
});

test("UI state is normalized to a safe, bounded allowlist", () => {
  assert.deepEqual(normalizeUiState({
    theme: "remote", brightness: 999, activeApp: "../../etc/passwd",
    reducedMotion: "yes", ecoMode: true,
  }), {
    theme: "dark", brightness: 100, activeApp: "Обзор",
    reducedMotion: false, ecoMode: true,
  });
});

test("semantic snapshot only accepts same local owner and UI-only state", () => {
  const snapshot = createSemanticSnapshot({
    state: { theme: "light", brightness: 75, activeApp: "Файлы" },
    ownerId: "local-session-1",
    capturedAt: 123456,
  });
  assert.equal(validateSemanticSnapshot(snapshot, "local-session-1"), true);
  assert.equal(validateSemanticSnapshot(snapshot, "other-session"), false);
  assert.equal(validateSemanticSnapshot({
    ...snapshot, externalResourcesIncluded: true,
  }, "local-session-1"), false);
  assert.equal(snapshot.credentialsIncluded, false);
});

test("intent plan is preview-only until explicitly approved and fresh", () => {
  const state = normalizeUiState({ theme: "dark" });
  const plan = buildIntentPlan("включи экономичный режим", state, 7);
  assert.equal(plan.valid, true);
  assert.equal(plan.status, "awaiting-approval");
  assert.equal(plan.localOnly, true);
  assert.equal(intentExecutionDecision(plan, {
    approved: false, currentRevision: 7, sameLocalSession: true,
  }), "deny-user-approval");
  assert.equal(intentExecutionDecision(plan, {
    approved: true, currentRevision: 6, sameLocalSession: true,
  }), "deny-stale-preview");
  assert.equal(intentExecutionDecision(plan, {
    approved: true, currentRevision: 7, sameLocalSession: true,
  }), "dispatch-approved-local-action");
  assert.equal(buildIntentPlan("выполни произвольную команду", state).valid, false);
});

test("ephemeral actions are context-bound and do not expose arbitrary execution", () => {
  const actions = ephemeralActionsFor("files");
  assert.deepEqual(actions.map((item) => item.id), ["snapshot", "privacy"]);
  assert.ok(actions.every((item) => item.capability.includes(".")));
});

test("adaptive rendering degrades safely for reduced motion and eco mode", () => {
  assert.equal(adaptiveRenderProfile({ reducedMotion: true }).animation, "disabled");
  assert.equal(adaptiveRenderProfile({ ecoMode: true }).optionalFramesPerSecond, 15);
  assert.equal(adaptiveRenderProfile({}).glassFallback, "opaque-readable-surface");
});

test("gaze requires explicit opt-in, dwell, confidence and separate confirmation", () => {
  assert.equal(gazeIntentDecision({ fixationMs: 900, confidence: 0.95 }), "deny-no-consent");
  assert.equal(gazeIntentDecision({ optedIn: true, fixationMs: 300, confidence: 0.99 }), "deny-dwell-threshold");
  assert.equal(gazeIntentDecision({ optedIn: true, fixationMs: 900, confidence: 0.6 }), "deny-low-confidence");
  assert.equal(gazeIntentDecision({ optedIn: true, fixationMs: 900, confidence: 0.95 }), "require-independent-confirmation");
});

test("privacy flow is deny-by-default and never exports remotely", () => {
  assert.equal(privacyFlowDecision({ localOnly: true }), "deny-by-default");
  assert.equal(privacyFlowDecision({
    source: "clipboard", destination: "remote-network", localOnly: true,
    explicitConsent: true, capabilityGranted: true,
  }), "deny-external-transfer");
  assert.equal(privacyFlowDecision({
    source: "workspace", destination: "local-index", localOnly: true,
    explicitConsent: true, capabilityGranted: true,
  }), "allow-declared-local-flow");
});
