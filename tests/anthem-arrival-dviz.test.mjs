import test from "node:test";
import assert from "node:assert/strict";
import { readFile } from "node:fs/promises";
import { dirname, resolve } from "node:path";
import { fileURLToPath } from "node:url";
import { execFileSync } from "node:child_process";

const root = resolve(dirname(fileURLToPath(import.meta.url)), "..");
const read = path => readFile(resolve(root, path), "utf8");

test("installed ANTHEM entry points expose Arrival and DVIZ", async () => {
  const [index, blackline] = await Promise.all([
    read("mobile-dak/index.html"),
    read("mobile-dak/blackline.html")
  ]);
  for (const source of [index, blackline]) {
    assert.match(source, /arrival-suite\.js/);
    assert.match(source, /dviz\.js/);
    assert.match(source, /arrival-suite\.css/);
    assert.match(source, /dviz\.css/);
  }
  assert.match(index, /data-app="arrival"/);
  assert.match(index, /data-app="dviz"/);
  const appJs = await read("mobile-dak/app.js");
  for (const id of ["staydesk","bookingflow","guestpass","idreview","houserules","feedesk","keydesk","guestinbox","localguide","checkout","turnover","channelbridge","insights"]) assert.ok(appJs.includes('id:"' + id + '"'));
  assert.match(blackline, /id:"arrival"/);
  assert.match(blackline, /id:"dviz"/);
});

test("offline shell caches every Arrival and DVIZ asset", async () => {
  const sw = await read("mobile-dak/sw.js");
  for (const asset of ["arrival-suite.js", "arrival-suite.css", "dviz.js", "dviz.css"]) {
    assert.ok(sw.includes(asset), "missing offline asset: " + asset);
  }
  assert.match(sw, /dak-anthem-shell-v5/);
});

test("Arrival Suite has thirteen focused workbenches and local-first privacy boundaries", async () => {
  const source = await read("mobile-dak/arrival-suite.js");
  const block = source.match(/const modules = \[([\s\S]*?)\n  \];/);
  assert.ok(block, "module registry must exist");
  assert.equal((block[1].match(/^\s+\["/gm) || []).length, 13);
  for (const feature of ["staydesk","bookingflow","guestpass","idreview","houserules","feedesk","keydesk","guestinbox","localguide","checkout","turnover","channelbridge","insights"]) {
    assert.ok(block[1].includes('"' + feature + '"'), "missing module: " + feature);
  }
  assert.match(source, /localStorage/);
  assert.match(source, /No biometric match/);
  assert.match(source, /Do not photograph, upload or type identity-document numbers/);
});

test("DVIZ has eighteen activity categories and author-controlled ECHO", async () => {
  const source = await read("mobile-dak/dviz.js");
  const block = source.match(/const categories = \[([\s\S]*?)\n  \];/);
  assert.ok(block, "category registry must exist");
  assert.equal((block[1].match(/"[^"]+"/g) || []).length, 18);
  assert.match(source, /DVIZ ECHO/);
  assert.match(source, /I CONFIRM THIS MEANING/);
  assert.match(source, /localStorage/);
});

test("Arrival and DVIZ scripts pass Node syntax parsing", () => {
  for (const path of ["mobile-dak/arrival-suite.js", "mobile-dak/dviz.js"]) {
    execFileSync(process.execPath, ["--check", resolve(root, path)]);
  }
});

test("ANTHEM dark palette uses black, white and Volt lime", async () => {
  const tokens = await read("mobile/anthem.tokens.css");
  assert.match(tokens, /--anthem-chassis:\s*#050505/);
  assert.match(tokens, /--anthem-text:\s*#FFFFFF/);
  assert.match(tokens, /--anthem-red:\s*#D7FF00/);
  assert.match(tokens, /--anthem-olive:\s*#D7FF00/);
});