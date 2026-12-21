import test from "node:test";
import assert from "node:assert/strict";
import { readFile } from "node:fs/promises";
import { validateWallpaperPack } from "../tools/mora-art/validate.mjs";

const root = new URL("../", import.meta.url);
const read = (path) => readFile(new URL(path, root), "utf8");

test("MORA art pack validates as a local vector library", async () => {
  const result = await validateWallpaperPack();
  assert.equal(result.wallpapers, 13);
  assert.equal(result.default, "mora-expedition");
  assert.equal(result.themeModes, 2);
});

test("cinematic desktop layers onto the existing host shell without deleting its entry points", async () => {
  const html = await read("desktop/index.html");
  const js = await read("desktop/mora-cinematic.js");
  const css = await read("desktop/mora-cinematic.css");
  assert.match(html, /mora-visual-tokens\.v1\.css/);
  assert.match(html, /mora-cinematic\.css/);
  assert.match(html, /mora-cinematic\.js/);
  assert.match(html, /ui-resolution-layout-v2\.css/);
  assert.match(css, /#ux-desktop-tools/);
  for (const id of ["appDialog", "commandDialog", "fileWorkbench", "newsroomFrame", "searchTrigger", "themeToggle"]) {
    assert.match(html, new RegExp('id="' + id + '"'), "missing host-shell integration point: " + id);
  }
  assert.match(js, /data-mora-app/);
  assert.match(js, /data-mora-space/);
  assert.match(js, /dak\.mora\.desktop\.tasks\.v1/);
  assert.match(js, /Europe\/Kyiv/);
  assert.match(js, /NOT ATTACHED/);
  assert.match(css, /prefers-reduced-motion/);
  assert.match(css, /max-width:760px/);
  assert.match(css, /--mora-widget-rail/);
  assert.doesNotMatch(js, /navigator\.hardwareConcurrency|performance\.memory|deviceMemory/, "the preview must not invent machine telemetry");
});

test("art tooling and desktop presentation remain offline-first", async () => {
  const gallery = await read("tools/mora-art/index.html");
  const validator = await read("tools/mora-art/validate.mjs");
  const desktopCss = await read("desktop/mora-cinematic.css");
  assert.match(gallery, /wallpapers\.v1\.json/);
  assert.match(gallery, /show-safe/);
  assert.match(gallery, /id="svgInput"/);
  assert.match(gallery, /unsafeContent/);
  assert.match(gallery, /hide-widgets/);
  assert.ok(gallery.includes('body[data-theme="light"]'));
  assert.match(gallery, /window\.print/);
  assert.match(validator, /contrast\(/);
  assert.doesNotMatch(gallery, /https?:\/\/(?!www\.w3\.org\/2000\/svg)/i);
  assert.doesNotMatch(desktopCss, /@import\s+url\(['"]?https?:/i);
});
