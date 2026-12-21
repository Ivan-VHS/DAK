import test from "node:test";
import assert from "node:assert/strict";
import { readFile } from "node:fs/promises";
import { continuityPanelMarkup, normalizeLocalApiBase } from "../continuity-panel.js";

const app = await readFile(new URL("../app.js", import.meta.url), "utf8");
const html = await readFile(new URL("../index.html", import.meta.url), "utf8");
const worker = await readFile(new URL("../service-worker.js", import.meta.url), "utf8");
const registry = JSON.parse(await readFile(new URL("../../../mora/apps.json", import.meta.url), "utf8"));

test("Continuity is registered in the launcher, runtime app map and PWA asset cache", () => {
  assert.ok(html.includes('data-app="continuity"'));
  assert.ok(app.includes('case "continuity":'));
  assert.ok(app.includes("initializeContinuityPanel(appWindow)"));
  assert.ok(registry.built_in_apps.some((entry) => entry.id === "continuity"));
  assert.ok(worker.includes('"./continuity-panel.js"'));
});

test("panel exposes read-only LCO and ecosystem evidence surfaces", () => {
  const markup = continuityPanelMarkup();
  assert.ok(markup.includes('data-continuity-action="summary"'));
  assert.ok(markup.includes('data-continuity-action="observations"'));
  assert.ok(markup.includes('data-continuity-action="evidence"'));
  assert.ok(markup.includes('data-continuity-api-token'));
  assert.ok(markup.includes("read-only"));
  assert.ok(markup.includes("producer_asserted_unverified"));
});

test("local API origin validation rejects non-loopback and unsafe URL forms", () => {
  assert.equal(normalizeLocalApiBase("http://127.0.0.1:8765"), "http://127.0.0.1:8765");
  assert.equal(normalizeLocalApiBase("http://localhost:8765/"), "http://localhost:8765");
  for (const value of [
    "https://127.0.0.1:8765",
    "http://example.com:8765",
    "http://127.0.0.1",
    "http://user@127.0.0.1:8765",
    "http://127.0.0.1:8765/private",
    "http://127.0.0.1:8765/?token=secret"
  ]) {
    assert.throws(() => normalizeLocalApiBase(value), /локальн|порт|URL/i, value);
  }
});
