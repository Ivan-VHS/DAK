import assert from "node:assert/strict";
import { readFile } from "node:fs/promises";
import test from "node:test";
import vm from "node:vm";

const root = new URL("../", import.meta.url);
const read = path => readFile(new URL(path, root), "utf8");
const [page, shell, shellHtml, docs] = await Promise.all([
  read("desktop/pomni/index.html"),
  read("desktop/app.js"),
  read("desktop/index.html"),
  read("desktop/README.md")
]);
const inline = page.match(/<script>([\s\S]*?)<\/script>/);
assert.ok(inline, "Pomni must include its self-contained application script");

test("Pomni application script parses as standard browser JavaScript", () => {
  assert.doesNotThrow(() => new vm.Script(inline[1], { filename: "desktop/pomni/index.html" }));
  assert.doesNotThrow(() => new vm.Script(shell, { filename: "desktop/app.js" }));
});

test("Pomni exposes task and note CRUD, search and completion controls", () => {
  for (const id of ["editor", "title", "body", "kind", "priority", "tags", "due", "search", "items", "export", "importBtn"]) {
    assert.match(page, new RegExp('id="' + id + '"'), "missing Pomni control " + id);
  }
  for (const feature of ["data-edit", "data-delete", "data-done", "data-filter", "data-view"]) {
    assert.ok(page.includes(feature), "missing interaction " + feature);
  }
});

test("Pomni storage and transfer remain bounded and local-first", () => {
  assert.match(page, /duckos\.pomni\.items\.v1/);
  assert.match(page, /LIMIT=500/);
  assert.match(page, /MAX_BYTES=2\*1024\*1024/);
  assert.match(page, /localStorage\.setItem/);
  assert.match(page, /confirm\('Импорт заменит текущие записи/);
  assert.match(page, /file\.size>MAX_BYTES/);
  assert.doesNotMatch(page, /fetch\(|XMLHttpRequest|WebSocket|window\.open\(/);
});

test("DuckOS launches Pomni in its dedicated application iframe", () => {
  assert.match(shellHtml, /data-app="Pomni"/, "Pomni must have a visible launcher entry");
  assert.match(shellHtml, /id="pomniFrame"/);
  assert.match(shellHtml, /src="pomni\/index\.html"/);
  assert.match(shell, /const isPomni = name === 'Pomni'/);
  assert.match(shell, /pomniFrame\.hidden = !isPomni/);
  assert.match(docs, /Pomni — local tasks and notes/);
});
