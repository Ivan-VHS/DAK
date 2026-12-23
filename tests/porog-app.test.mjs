import test from "node:test";
import assert from "node:assert/strict";
import { readFile } from "node:fs/promises";
import { gunzipSync } from "node:zlib";

const root = new URL("../", import.meta.url);
const read = (path) => readFile(new URL(path, root));
function tarFiles(buffer) {
  const entries = new Map();
  let offset = 0;
  while (offset + 512 <= buffer.length) {
    const header = buffer.subarray(offset, offset + 512);
    if (header.every((value) => value === 0)) break;
    const name = header.subarray(0, 100).toString("utf8").split("\0", 1)[0];
    const prefix = header.subarray(345, 500).toString("utf8").split("\0", 1)[0];
    const path = (prefix ? prefix + "/" : "") + name;
    const size = Number.parseInt(header.subarray(124, 136).toString("utf8").split("\0", 1)[0].trim() || "0", 8);
    assert.ok(Number.isSafeInteger(size) && size >= 0 && offset + 512 + size <= buffer.length);
    if (path && size) entries.set(path.replace(/^\.\//, ""), buffer.subarray(offset + 512, offset + 512 + size));
    offset += 512 + Math.ceil(size / 512) * 512;
  }
  return entries;
}
test("Porog app bundle contains a complete twelve-module curriculum and all artwork", async () => {
  const archive = await read("mobile-dak/apps/porog/porog.bundle.tar.gz");
  const files = tarFiles(gunzipSync(archive));
  for (const path of ["index.html","app.css","app.js","curriculum.v1.json","porog-mark.svg","assets/school-courtyard.webp","assets/atelier-portrait.webp","assets/character-study.webp","assets/atelier-study.webp","docs/quality-gate.md"]) assert.ok(files.has(path), "bundle is missing " + path);
  const curriculum = JSON.parse(files.get("curriculum.v1.json").toString("utf8"));
  assert.equal(curriculum.schema, "porog.curriculum.v1");
  assert.equal(curriculum.modules.length, 12);
  assert.ok(files.get("app.css").length > 10000);
});
test("Porog loader is local, checks the package and has no remote script dependency", async () => {
  const html = await read("mobile-dak/apps/porog/index.html");
  assert.match(html.toString("utf8"), /DecompressionStream/);
  assert.match(html.toString("utf8"), /porog\.bundle\.tar\.gz/);
  assert.match(html.toString("utf8"), /curriculum\.v1\.json/);
  assert.doesNotMatch(html.toString("utf8"), /<script[^>]+src=["']https?:/i);
});
test("Porog art gate prohibits stick figures and demands completed volume", async () => {
  const files = tarFiles(gunzipSync(await read("mobile-dak/apps/porog/porog.bundle.tar.gz")));
  const gate = files.get("docs/quality-gate.md").toString("utf8").toLowerCase();
  assert.match(gate, /stickman|палочн/);
  assert.match(gate, /анатом/);
  assert.match(gate, /объём/);
  const app = files.get("index.html").toString("utf8");
  assert.match(app, /Палочные фигуры — не финальная иллюстрация/);
});
test("MORA and ANTHEM route Porog as a bounded browser/PWA app", async () => {
  const [desktop, mobile, mobileCatalog] = await Promise.all([
    read("desktop/system-apps.js"), read("mobile-dak/app.js"), read("mobile-dak/catalog/mobile-app-catalog.v1.json")
  ]);
  assert.match(desktop.toString("utf8"), /renderPorogSchool/);
  assert.match(mobile.toString("utf8"), /apps\/porog\/index\.html/);
  assert.equal(JSON.parse(mobileCatalog.toString("utf8")).builtInApps.some(a=>a.id==="porog-school"), true);
});
