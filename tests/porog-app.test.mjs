import test from "node:test";
import assert from "node:assert/strict";
import { readFile } from "node:fs/promises";
const root = new URL("../", import.meta.url);
const read = (path) => readFile(new URL(path, root), "utf8");
test("Porog is a self-contained first-party learning app", async () => {
 const html = await read("mobile-dak/apps/porog/index.html");
 assert.match(html, /<title>Порог/);
 assert.match(html, /var modules=\[/);
 assert.match(html, /id:"portfolio"/);
 assert.match(html, /data-view/);
 assert.doesNotMatch(html, /<script[^>]+src=["']https?:/i);
 assert.doesNotMatch(html, /<link[^>]+href=["']https?:/i);
});
test("Porog curriculum has twelve unique learning modules", async () => {
 const html = await read("mobile-dak/apps/porog/index.html");
 const match = html.match(/var modules=\[([\s\S]*?)\];\s*var stages=/);
 assert.ok(match);
 const ids = [...match[1].matchAll(/\bid:"([^"]+)"/g)].map(x=>x[1]);
 assert.equal(ids.length, 12);
 assert.equal(new Set(ids).size, 12);
});
test("Porog art gate explicitly rejects stick figures", async () => {
 const html = await read("mobile-dak/apps/porog/index.html");
 assert.match(html, /Палочные фигуры — не финальная иллюстрация/);
 assert.match(html, /убедительная анатомия/);
 assert.match(html, /полноценные массы тела/);
});
test("Porog progress is local-only and resettable", async () => {
 const html = await read("mobile-dak/apps/porog/index.html");
 assert.match(html, /dak\.porog\.progress\.v1/);
 assert.match(html, /localStorage/);
 assert.match(html, /Сбросить мой прогресс/);
});
test("MORA and ANTHEM route to the self-contained app", async () => {
 const [desktop,mobile,catalog] = await Promise.all([read("desktop/system-apps.js"),read("mobile-dak/app.js"),read("mobile-dak/catalog/mobile-app-catalog.v1.json")]);
 assert.match(desktop, /renderPorogSchool/);
 assert.match(mobile, /apps\/porog\/index\.html/);
 assert.equal(JSON.parse(catalog).builtInApps.some(a=>a.id==="porog-school"), true);
});
