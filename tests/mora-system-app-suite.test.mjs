import test from "node:test";
import assert from "node:assert/strict";
import { readFile } from "node:fs/promises";
import {
  SYSTEM_APP_IDS, isSafePanelReference, parseTerminalCommand,
  validateBackupSnapshot, validateSystemAppManifest, validateWorkspaceState
} from "../desktop/system-app-contract.js";

const root = new URL("../", import.meta.url);
const suite = validateSystemAppManifest(JSON.parse(await readFile(new URL("desktop/system-apps.json", root), "utf8")));
const mora = JSON.parse(await readFile(new URL("mora/apps.json", root), "utf8"));

test("the eleven-screen suite extends Mora without replacing existing app identities", () => {
  assert.equal(suite.length, 11);
  assert.deepEqual(suite.map((item) => item.id), SYSTEM_APP_IDS);
  const canonicalIds = new Set(mora.built_in_apps.map((item) => item.id));
  assert.ok(suite.some((item) => item.id === "porog-school"));
  assert.ok(canonicalIds.has("porog-school"));
  for (const item of suite.filter((entry) => entry.canonical_id)) assert.ok(canonicalIds.has(item.canonical_id));
});

test("all browser routes are same-id relative references", () => {
  for (const item of suite) assert.equal(isSafePanelReference(item.id, item.panel), true);
  assert.equal(isSafePanelReference("dak-store", "../system-apps.js#dak-store"), false);
  assert.equal(isSafePanelReference("dak-store", "desktop/system-apps.js#other"), false);
});

test("terminal accepts only its documented non-shell command vocabulary", () => {
  assert.equal(parseTerminalCommand("help").action, "help");
  assert.equal(parseTerminalCommand("status").action, "status");
  assert.equal(parseTerminalCommand("apps").action, "apps");
  assert.equal(parseTerminalCommand("open kavun").appId, "kavun");
  for (const input of ["rm -rf /", "help; status", "open ../../etc/passwd", "exec calc", "open unknown"]) {
    assert.equal(parseTerminalCommand(input).ok, false, input);
  }
});

test("workspace persistence validates bounds, unique ids and active workspace", () => {
  const state = { version:1, activeId:"ws-main", workspaces:[
    {id:"ws-main",name:"Основное",createdAt:"2026-12-21T00:00:00.000Z"}
  ]};
  assert.deepEqual(validateWorkspaceState(state), state);
  assert.throws(() => validateWorkspaceState({...state,activeId:"missing"}));
  assert.throws(() => validateWorkspaceState({...state,workspaces:[...state.workspaces,state.workspaces[0]]}));
});

test("DAK Cloud snapshots reject wrong schemas and out-of-range preferences", () => {
  const snapshot = {
    schema:"dak.mora.snapshot.v1", version:1, createdAt:"2026-12-21T00:00:00.000Z",
    workspaces:{version:1,activeId:"ws-main",workspaces:[
      {id:"ws-main",name:"Основное",createdAt:"2026-12-21T00:00:00.000Z"}
    ]},
    preferences:{reducedMotion:false,highContrast:false,scale:1}, requests:["dak-store"]
  };
  assert.deepEqual(validateBackupSnapshot(snapshot), snapshot);
  assert.throws(() => validateBackupSnapshot({...snapshot,schema:"remote-cloud-v1"}));
  assert.throws(() => validateBackupSnapshot({...snapshot,preferences:{...snapshot.preferences,scale:9}}));
});
