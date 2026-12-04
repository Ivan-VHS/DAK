import test from "node:test";
import assert from "node:assert/strict";
import { readFile } from "node:fs/promises";
import {
  ARCHETYPES,
  createAetherWin03Markup,
  normalizeAetherState
} from "../ecosystem/mora/aether-win03.js";

const root = new URL("../", import.meta.url);
const read = (path) => readFile(new URL(path, root), "utf8");

test("AETHER-WIN03 creates bounded default task and manual route records", () => {
  const state = normalizeAetherState(null);
  assert.equal(state.version, 1);
  assert.equal(state.theme, "dark");
  assert.equal(state.archetype, "cable");
  assert.equal(state.compact, false);
  assert.equal(state.tasks.length, 3);
  assert.equal(state.routes.length, 3);
  assert.equal(state.selectedRoute, 0);
  assert.ok(state.routes.every((route) => typeof route.note === "string"));
});

test("AETHER-WIN03 preserves intentionally empty task and route lists", () => {
  const state = normalizeAetherState({
    tasks: [],
    routes: [],
    selectedRoute: 8
  });
  assert.deepEqual(state.tasks, []);
  assert.deepEqual(state.routes, []);
  assert.equal(state.selectedRoute, 0);
});

test("AETHER-WIN03 normalizes invalid themes, profiles, ids and selected route", () => {
  const state = normalizeAetherState({
    theme: "system",
    archetype: "__proto__",
    compact: true,
    selectedRoute: 99,
    tasks: [
      { id: "bad id", text: "  <img src=x onerror=alert(1)>  ", done: "true" },
      { id: "bad id", text: "Second task", done: true },
      { id: "ignored", text: "   ", done: false }
    ],
    routes: [
      { id: "node:1", name: "Node 1", note: "  note  " },
      { id: "node:2", text: "Node 2", note: 42 }
    ]
  });

  assert.equal(state.theme, "dark");
  assert.equal(state.archetype, "cable");
  assert.equal(state.compact, true);
  assert.equal(state.selectedRoute, 1);
  assert.equal(state.tasks.length, 2);
  assert.equal(state.tasks[0].text, "<img src=x onerror=alert(1)>");
  assert.equal(state.tasks[0].done, false);
  assert.equal(state.tasks[1].done, true);
  assert.notEqual(state.tasks[0].id, state.tasks[1].id);
  assert.equal(state.routes[0].note, "note");
  assert.equal(state.routes[1].note, "");
});

test("AETHER-WIN03 enforces record and text limits", () => {
  const state = normalizeAetherState({
    tasks: Array.from({ length: 120 }, (_, i) => ({
      id: "task-" + i,
      text: "T".repeat(220),
      done: i % 2 === 0
    })),
    routes: Array.from({ length: 50 }, (_, i) => ({
      id: "route-" + i,
      name: "R".repeat(140),
      note: "N".repeat(600)
    }))
  });

  assert.equal(state.tasks.length, 100);
  assert.equal(state.routes.length, 32);
  assert.equal(state.tasks[0].text.length, 180);
  assert.equal(state.routes[0].text.length, 100);
  assert.equal(state.routes[0].note.length, 500);
});

test("all four archetypes are available and carry distinct semantic accents", () => {
  assert.deepEqual(Object.keys(ARCHETYPES), ["cable", "spectre", "ging", "shanks"]);
  assert.equal(new Set(Object.values(ARCHETYPES).map((profile) => profile.accent)).size, 4);
  assert.ok(Object.values(ARCHETYPES).every((profile) => profile.code && profile.summary));
});

test("AETHER-WIN03 markup exposes keyboard and assistive-technology affordances", () => {
  const markup = createAetherWin03Markup();
  for (const marker of [
    'data-aether-root',
    'data-aether-action="theme-toggle"',
    'data-aether-action="compact-toggle"',
    'data-aether-archetype="cable"',
    'data-aether-archetype="spectre"',
    'data-aether-archetype="ging"',
    'data-aether-archetype="shanks"',
    'data-aether-task-form',
    'data-aether-route-form',
    'aria-live="polite"',
    'role="status"',
    'data-progress-segments'
  ]) {
    assert.ok(markup.includes(marker), "missing markup contract: " + marker);
  }
});

test("MORA exposes AETHER-WIN03 through both its app registry and direct entry", async () => {
  const app = await read("ecosystem/mora/app.js");
  const index = await read("ecosystem/mora/index.html");
  const styles = await read("ecosystem/mora/styles.css");
  const aetherCss = await read("ecosystem/mora/aether-win03.css");
  const serviceWorker = await read("ecosystem/mora/service-worker.js");
  const aetherModule = await read("ecosystem/mora/aether-win03.js");

  assert.ok(app.includes('import { createAetherWin03Markup, initializeAetherWin03Panel } from "./aether-win03.js";'));
  assert.ok(app.includes('"aether-win03": { name: "AETHER-WIN03"'));
  assert.ok(app.includes('case "aether-win03":'));
  assert.ok(app.includes("initializeAetherWin03Panel(appWindow)"));
  assert.ok(app.includes('const DUCK_ACCENT = "#FFD700";'));
  assert.equal(app.includes("const DAK_ACCENT ="), false);

  assert.ok(index.includes('href="aether-win03.css"'));
  assert.ok(index.includes('href="aether-win03.html"'));
  assert.ok(index.includes("aether-launch-tile"));
  assert.ok(aetherCss.includes('.app-window[data-window="aether-win03"]'));
  assert.ok(aetherCss.includes('@media (max-width: 640px)'));
  assert.ok(aetherCss.includes("@media (prefers-reduced-motion: reduce)"));
  assert.ok(aetherCss.includes("--aether-data: #00d9ff"));
  assert.ok(aetherCss.includes("#f5c518"));
  assert.ok(aetherCss.includes("min-height: 44px"));
  assert.ok(aetherCss.includes(".aether-segment.is-current"));
  assert.ok(aetherModule.includes('classes.push("is-current")'));
  assert.ok(styles.includes(".status-control"));
  assert.ok(serviceWorker.includes('const CACHE = "mora-shell-v11-aether-win03"'));
  for (const asset of ["aether-win03.html", "aether-win03.css", "aether-win03.js"]) {
    assert.ok(serviceWorker.includes('"./' + asset + '"'), "service worker missing " + asset);
  }
});

test("the standalone AETHER entry uses only local assets", async () => {
  const html = await read("ecosystem/mora/aether-win03.html");
  assert.ok(html.includes('href="aether-win03.css"'));
  assert.ok(html.includes('from "./aether-win03.js"'));
  assert.ok(html.includes('href="./index.html"'));
  assert.equal(/https?:\/\//.test(html), false);
});
