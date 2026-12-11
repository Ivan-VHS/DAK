import test from "node:test";
import assert from "node:assert/strict";
import { readFile } from "node:fs/promises";

const read = (path) => readFile(new URL(path, import.meta.url), "utf8");

test("installed DAK ANTHEM opens BLACKLINE and shares one local theme layer", async () => {
  const [manifest, blackline, index] = await Promise.all([
    read("../mobile-dak/manifest.webmanifest"),
    read("../mobile-dak/blackline.html"),
    read("../mobile-dak/index.html"),
  ]);
  assert.equal(JSON.parse(manifest).start_url, "./blackline.html");
  for (const page of [blackline, index]) {
    assert.match(page, /\.\.\/mobile\/anthem\.tokens\.css/);
    assert.match(page, /\.\/blackline-theme\.css/);
  }
});

test("BLACKLINE uses the graphite, ivory, red and olive token palette", async () => {
  const tokens = await read("../mobile/anthem.tokens.css");
  for (const value of ["#08090A", "#101112", "#191A1B", "#E12C28", "#A0A672", "#F0ECE4"]) {
    assert.ok(tokens.includes(value), `missing visual token ${value}`);
  }
  assert.match(tokens, /prefers-reduced-motion/);
  assert.match(tokens, /:focus-visible/);
  assert.match(tokens, /--anthem-target-min:\s*44px/);
});

test("BLACKLINE theme remains local and available offline", async () => {
  const [theme, worker, baseStyles, nativeHeader] = await Promise.all([
    read("../mobile-dak/blackline-theme.css"),
    read("../mobile-dak/sw.js"),
    read("../mobile-dak/styles.css"),
    read("../mobile-dak/native/include/dak/anthem_visual.h"),
  ]);
  assert.match(theme, /\.phone, \.device/);
  assert.match(theme, /\.display-title/);
  assert.match(theme, /prefers-contrast/);
  assert.doesNotMatch(theme, /fonts\.googleapis\.com|https?:\/\//);
  assert.doesNotMatch(baseStyles, /fonts\.googleapis\.com/);
  assert.match(nativeHeader, /DAK_ANTHEM_BLACKLINE_DARK_RED_RGB UINT32_C\(0xE12C28\)/);
  assert.match(nativeHeader, /DAK_ANTHEM_BLACKLINE_DARK_OLIVE_RGB UINT32_C\(0xA0A672\)/);
  assert.match(worker, /\.\/blackline-theme\.css/);
  assert.match(worker, /\.\.\/mobile\/anthem\.tokens\.css/);
});

test("primary BLACKLINE modules preserve explicit provider boundaries", async () => {
  const page = await read("../mobile-dak/blackline.html");
  for (const moduleId of ['id:"command"', 'id:"archive"', 'id:"evidence"', 'id:"terminal"']) {
    assert.ok(page.includes(moduleId), `missing module ${moduleId}`);
  }
  assert.match(page, /PROVIDER REQUIRED/);
  assert.match(page, /NO EVENTS/);
  assert.match(page, /Command execution: disabled/);
  assert.match(page, /No command was executed/);
  assert.match(page, /LOCAL PREVIEW/);
});
