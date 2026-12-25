import test from "node:test";
import assert from "node:assert/strict";
import { readFile } from "node:fs/promises";

import {
  CONCEPT_APP_IDS,
  LEGACY_SUITE_MODULE_IDS,
  inspectBinaryHeader,
  parseConceptCommand
} from "../mora/concept-apps.js";

const root = new URL("../", import.meta.url);
const read = (path) => readFile(new URL(path, root), "utf8");

test("the complete concept catalogue is consolidated into Duck Suite modules", async () => {
  for (const id of [
    "files", "terminal", "git", "projects", "documents", "trash",
    "disk", "downloads", "duckbridge", "kaskad-studio", "kavun",
    "kabon", "gloverty", "illidia", "unify", "po", "poi", "poi-2",
    "seu-beu", "love-il", "red-sparrow", "potreby", "reaper-workbench",
    "pytyliki-workbench", "oplague-workbench", "ventusample-workbench"
  ]) {
    assert.ok(CONCEPT_APP_IDS.has(id), "missing suite module: " + id);
  }
  for (const id of ["mora-ai", "security", "updates", "workspace"]) {
    assert.ok(LEGACY_SUITE_MODULE_IDS.has(id), "missing system module: " + id);
  }

  const source = await read("mora/concept-apps.js");
  assert.match(source, /export function mountConceptSuite/u);
  assert.match(source, /data-suite-search/u);
  assert.match(source, /data-suite-id/u);
  assert.match(source, /renderLegacyPanel\(moduleId, content\)/u);
});

test("the terminal accepts only bounded Duck Suite commands", () => {
  assert.equal(parseConceptCommand("help").ok, true);
  assert.equal(parseConceptCommand("status").ok, true);
  assert.equal(parseConceptCommand("open files").appId, "files");
  assert.equal(parseConceptCommand("open kaskad-studio").appId, "kaskad-studio");
  assert.equal(parseConceptCommand("open security").appId, "security");
  assert.equal(parseConceptCommand("rm -rf /").ok, false);
  assert.equal(parseConceptCommand("open C:\\Windows\\System32").ok, false);
  assert.equal(parseConceptCommand("x".repeat(181)).ok, false);
});

test("DuckBridge recognizes PE32+ and ELF64 headers without executing files", () => {
  const pe = new Uint8Array(512);
  pe[0] = 0x4D;
  pe[1] = 0x5A;
  pe[0x3C] = 0x40;
  pe.set([0x50, 0x45, 0x00, 0x00], 0x40);
  pe.set([0x64, 0x86], 0x44);
  pe.set([0x03, 0x00], 0x46);
  pe.set([0x0B, 0x02], 0x58);
  const peResult = inspectBinaryHeader(pe);
  assert.equal(peResult.ok, true);
  assert.equal(peResult.format, "PE");
  assert.equal(peResult.machine, "x86_64");
  assert.equal(peResult.sections, 3);
  assert.equal(peResult.optionalHeader, "PE32+");

  const elf = new Uint8Array(128);
  elf.set([0x7F, 0x45, 0x4C, 0x46], 0);
  elf[4] = 2;
  elf[5] = 1;
  elf.set([0x3E, 0x00], 18);
  const elfResult = inspectBinaryHeader(elf);
  assert.equal(elfResult.ok, true);
  assert.equal(elfResult.format, "ELF");
  assert.equal(elfResult.class, "64-bit");
  assert.equal(elfResult.machine, "x86_64");
});

test("all legacy launchers and service workers resolve to one offline-capable suite", async () => {
  const app = await read("mora/app.js");
  const html = await read("mora/index.html");
  const worker = await read("mora/service-worker.js");
  const css = await read("mora/concept-apps.css");
  const registry = JSON.parse(await read("mora/apps.json"));

  assert.match(app, /appId = "duck-suite"/u);
  assert.match(app, /mountConceptSuite\(windowBody/u);
  assert.match(app, /__openSuiteSection/u);
  assert.match(html, /data-app="duck-suite"/u);
  assert.match(html, /duck-suite-launch-tile/u);
  const conceptApps = await read("mora/concept-apps.js");
  assert.match(conceptApps, /Potreby — Neo Arcade visual showcase/u);
  assert.match(conceptApps, /\.\.\/apps\/potreby\/preview\/index\.html/u);
  assert.equal(registry.built_in_apps.find((entry) => entry.id === "potreby").panel, "mora/app.js#duck-suite");
  assert.doesNotMatch(html, /id="extension-app-grid"/u);
  assert.match(css, /\.duck-suite-sidebar/u);
  assert.match(css, /\.duck-suite-nav-item/u);
  assert.match(worker, /"\.\/concept-apps\.js"/u);
  assert.match(worker, /"\.\/concept-apps\.css"/u);
  assert.ok(registry.built_in_apps.some((appEntry) => appEntry.id === "duck-suite"));
  assert.equal(new Set(registry.built_in_apps.map((appEntry) => appEntry.id)).size,
    registry.built_in_apps.length);
  assert.match(registry.shell.data_policy, /local_first_browser_profile/u);
});

test("home widgets do not expose fictional financial or device telemetry", async () => {
  const html = await read("mora/index.html");
  assert.doesNotMatch(html, /₴ 1 840|₴ 2 500|ONLINE|ОФЛАЙН/u);
  assert.match(html, /Ручной журнал/u);
  assert.match(html, /НЕ ПОДКЛЮЧЕНО/u);
});
