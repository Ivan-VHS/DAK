import test from "node:test";
import assert from "node:assert/strict";
import { readFile } from "node:fs/promises";
import {
  DUCK_SYSTEM_APP_IDS, DUCK_SYSTEM_APP_DEFINITIONS,
  createDefaultDuckSystemState, validateDuckSystemState,
  duckSystemPanelMarkup
} from "../ecosystem/mora/duck-system-apps.js";

test("the six new Mora apps are registered exactly once", async () => {
  assert.equal(DUCK_SYSTEM_APP_IDS.length, 6);
  assert.deepEqual(Object.keys(DUCK_SYSTEM_APP_DEFINITIONS).sort(), [...DUCK_SYSTEM_APP_IDS].sort());
  const manifest = JSON.parse(await readFile(new URL("../mora/apps.json", import.meta.url), "utf8"));
  const ids = manifest.built_in_apps.map((entry) => entry.id);
  for (const id of DUCK_SYSTEM_APP_IDS) assert.equal(ids.filter((entry) => entry === id).length, 1, id);
});

test("default profile and preferences pass strict bounded validation", () => {
  const state = createDefaultDuckSystemState();
  assert.equal(validateDuckSystemState(state), true);
  assert.equal(validateDuckSystemState({ ...state, activeProfileId: "missing" }), false);
  assert.equal(validateDuckSystemState({ ...state, profiles: [...state.profiles, state.profiles[0]] }), false);
  assert.equal(validateDuckSystemState({ ...state, appearance: { ...state.appearance, scale: 300 } }), false);
  assert.equal(validateDuckSystemState({ ...state, wallpaper: "../../outside.svg" }), false);
});

test("all six pages contain real controls and accurate capability boundaries", () => {
  for (const id of DUCK_SYSTEM_APP_IDS) {
    const html = duckSystemPanelMarkup(id);
    assert.ok(html.length > 400, id);
    assert.match(html, /duck-system-boundary/u, id);
  }
  assert.match(duckSystemPanelMarkup("accounts"), /не создаются/u);
  assert.match(duckSystemPanelMarkup("rescue-scan"), /READ ONLY/u);
  assert.match(duckSystemPanelMarkup("emergency"), /загрузочная recovery-среда/u);
  assert.match(duckSystemPanelMarkup("live-wallpapers"), /native wallpaper engine/u);
  assert.equal(duckSystemPanelMarkup("unknown"), "");
});
