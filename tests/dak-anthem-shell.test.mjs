import test from "node:test";
import assert from "node:assert/strict";
import "../mobile-dak/shell-core.js";

const Core = globalThis.DAKAnthemCore;

test("Blackline state starts with bounded local workspaces and shell-only controls", () => {
  const state = Core.defaultState();
  assert.equal(state.version, 1);
  assert.equal(state.workspaces.length, 4);
  assert.equal(state.currentWorkspace, "development");
  assert.equal(state.control.wifiUi, true);
  assert.equal(state.control.brightness, 72);
});

test("state normalisation clamps numeric preferences and ignores unknown app IDs", () => {
  const input = Core.defaultState();
  input.settings.fontScale = 9;
  input.control.brightness = -200;
  input.control.volume = 500;
  input.appEnabled = { files: false, unknown: false };
  const state = Core.normaliseState(input);
  assert.equal(state.settings.fontScale, 1.4);
  assert.equal(state.control.brightness, 10);
  assert.equal(state.control.volume, 100);
  assert.deepEqual(state.appEnabled, { files: false });
});

test("state normalisation enforces workspace, notification and note limits", () => {
  const input = Core.defaultState();
  input.workspaces = Array.from({ length: 20 }, (_, i) => ({ id: "ws-" + i, name: "W".repeat(100), pinned: ["files", "files", "unknown"] }));
  input.currentWorkspace = "ws-19";
  input.notes = "N".repeat(Core.MAX_NOTES_CHARS + 200);
  input.notifications = Array.from({ length: 100 }, (_, i) => ({ id: String(i), title: "event", at: new Date(0).toISOString() }));
  const state = Core.normaliseState(input);
  assert.equal(state.workspaces.length, Core.MAX_WORKSPACES);
  assert.equal(state.currentWorkspace, "ws-0");
  assert.equal(state.workspaces[0].name.length, 32);
  assert.deepEqual(state.workspaces[0].pinned, ["files"]);
  assert.equal(state.notes.length, Core.MAX_NOTES_CHARS);
  assert.equal(state.notifications.length, Core.MAX_NOTIFICATIONS);
});

test("corrupt or oversized persisted state safely falls back to defaults", () => {
  const corrupt = { getItem: () => "{bad json" };
  const oversized = { getItem: () => "x".repeat(300000) };
  assert.equal(Core.loadState(corrupt).currentWorkspace, "development");
  assert.equal(Core.loadState(oversized).workspaces.length, 4);
});

test("state persistence stores a normalised versioned document", () => {
  let stored = null;
  const storage = { setItem: (_key, value) => { stored = value; }, getItem: () => stored };
  const state = Core.defaultState();
  state.currentWorkspace = "media";
  assert.equal(Core.saveState(storage, state), true);
  assert.equal(JSON.parse(stored).version, 1);
  assert.equal(Core.loadState(storage).currentWorkspace, "media");
  assert.equal(Core.saveState(null, state), false);
});

test("settings import validates a versioned contract and rejects oversized or malformed input", () => {
  const document = {
    contract: Core.SETTINGS_CONTRACT,
    preferences: { theme: "light", reduceMotion: true, highContrast: false, powerSaver: true, fontScale: 1.2 }
  };
  assert.deepEqual(Core.validateSettingsImport(document), document.preferences);
  assert.throws(() => Core.validateSettingsImport("{"), /IMPORT_INVALID_JSON/);
  assert.throws(() => Core.validateSettingsImport("x".repeat(70000)), /IMPORT_TOO_LARGE/);
  assert.throws(() => Core.validateSettingsImport({ contract: "wrong", preferences: {} }), /IMPORT_CONTRACT_MISMATCH/);
  assert.throws(() => Core.validateSettingsImport({ ...document, preferences: { ...document.preferences, fontScale: 3 } }), /IMPORT_SCALE_INVALID/);
});

test("terminal accepts only deterministic read-only commands and known targets", () => {
  assert.deepEqual(Core.parseTerminalCommand("help"), { command: "help" });
  assert.deepEqual(Core.parseTerminalCommand("open files"), { command: "open", target: "files" });
  assert.deepEqual(Core.parseTerminalCommand("open ventusample"), { command: "open", target: "ventusample" });
  assert.throws(() => Core.parseTerminalCommand("rm -rf /"), /COMMAND_NOT_ALLOWLISTED/);
  assert.throws(() => Core.parseTerminalCommand("open unknown-app"), /TARGET_NOT_IN_CATALOG/);
  assert.throws(() => Core.parseTerminalCommand("help; reboot"), /SHELL_SYNTAX_NOT_ALLOWED/);
  assert.throws(() => Core.parseTerminalCommand("help | sh"), /SHELL_SYNTAX_NOT_ALLOWED/);
  assert.throws(() => Core.parseTerminalCommand("x".repeat(161)), /COMMAND_LENGTH_INVALID/);
});

test("byte formatter reports unavailable values instead of inventing measurements", () => {
  assert.equal(Core.formatBytes(NaN), "Недоступно");
  assert.equal(Core.formatBytes(0), "0 Б");
  assert.equal(Core.formatBytes(1024), "1.0 КиБ");
  assert.equal(Core.formatBytes(1024 ** 3), "1.0 ГиБ");
});