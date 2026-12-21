import test from "node:test";
import assert from "node:assert/strict";
import { readFile } from "node:fs/promises";
const read = path => readFile(new URL("../"+path, import.meta.url),"utf8");
test("mobile shell has viewport, manifest and semantic primary navigation",async()=>{
 const html=await read("index.html");
 assert.match(html,/name="viewport"/);assert.match(html,/rel="manifest"/);assert.match(html,/aria-label="Primary navigation"/);
});
test("shell labels preview boundaries instead of claiming a connected kernel",async()=>{
 const html=await read("index.html"),js=await read("app.js");
 assert.match(html,/Kernel session not connected/);assert.match(js,/no privileged system connection/);
});
test("offline cache is same-origin static shell only",async()=>{
 const sw=await read("sw.js");assert.match(sw,/CACHE="mobile-dak-shell-v1"/);assert.match(sw,/event\.request\.method!=="GET"/);assert.match(sw,/self\.location\.origin/);
});
test("app catalogue and search remain local and deterministic",async()=>{
 const js=await read("app.js");assert.match(js,/const apps=\[/);assert.match(js,/renderApps\(e\.target\.value\)/);assert.match(js,/toLowerCase\(\)\.includes/);
});
test("mobile layout honors safe areas and reduced motion",async()=>{
 const css=await read("styles.css");assert.match(css,/env\(safe-area-inset-bottom\)/);assert.match(css,/prefers-reduced-motion:reduce/);assert.match(css,/min-width:481px/);
});