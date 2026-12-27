import test from "node:test";
import assert from "node:assert/strict";
import { readFile } from "node:fs/promises";

const read = (path) => readFile(new URL(path, import.meta.url), "utf8");

test("DAK Alive defines exactly twenty distinct Russian cursor states", async () => {
  const manifest = JSON.parse(await read("../mora/cursors/manifest.json"));
  assert.equal(manifest.schema, "dak.cursor-theme.v1");
  assert.equal(manifest.cursors.length, 20);
  assert.equal(manifest.theme.frames, 4);
  assert.equal(manifest.theme.size, 32);
  assert.equal(new Set(manifest.cursors.map((cursor) => cursor.id)).size, 20);
  assert.equal(new Set(manifest.cursors.map((cursor) => cursor.file)).size, 20);
  for (const cursor of manifest.cursors) {
    assert.match(cursor.name, /[А-Яа-яЁё]/, cursor.id + " has a Russian name");
    assert.match(cursor.description, /[А-Яа-яЁё]/, cursor.id + " has a Russian description");
    assert.ok(Array.isArray(cursor.hotspot) && cursor.hotspot.length === 2);
    for (const coordinate of cursor.hotspot) assert.ok(Number.isInteger(coordinate) && coordinate >= 0 && coordinate < 32);
    assert.ok(cursor.duration_ms >= 50 && cursor.duration_ms <= 1000);
  }
});

test("SVG sprite contains one editable animated symbol for every manifest entry", async () => {
  const manifest = JSON.parse(await read("../mora/cursors/manifest.json"));
  const sprite = await read("../mora/cursors/cursors.svg");
  const ids = [...sprite.matchAll(/<symbol\s+id="([^"]+)"/g)].map((match) => match[1]);
  assert.equal(ids.length, 20);
  assert.deepEqual(new Set(ids), new Set(manifest.cursors.map((cursor) => cursor.id)));
  assert.equal((sprite.match(/id="motion"/g) || []).length, 20);
  assert.equal((sprite.match(/id="accent"/g) || []).length, 20);
});

test("theme builder validates aliases and offers a dependency-free source check", async () => {
  const [builder, docs, readme] = await Promise.all([
    read("../tools/build_mora_cursor_theme.py"),
    read("../docs/desktop/CURSOR_THEME.md"),
    read("../mora/cursors/README.md")
  ]);
  assert.match(builder, /def check_sources/);
  assert.match(builder, /ANIMATION_TRANSFORMS/);
  assert.match(builder, /component_pattern\.fullmatch/);
  assert.match(builder, /refusing to write through a symlinked cursor directory/);
  assert.match(builder, /xcursorgen/);
  assert.match(builder, /python3-cairosvg/);
  assert.match(docs, /XCURSOR_THEME=DAK-Alive/);
  assert.match(readme, /четыре кадра/);
});

test("live image installs the cursor generator and selects DAK Alive before starting Mora", async () => {
  const [hook, packages, session] = await Promise.all([
    read("../packaging/live-build/0500-install-dak.hook.chroot"),
    read("../packaging/live-build/dak.list.chroot"),
    read("../packaging/live-build/dak-session")
  ]);
  assert.match(packages, /^xcursorgen$/m);
  assert.match(packages, /^python3-cairosvg$/m);
  assert.match(hook, /build_mora_cursor_theme\.py/);
  assert.match(hook, /\/usr\/share\/icons\/DAK-Alive/);
  assert.match(session, /XCURSOR_THEME=DAK-Alive/);
  assert.match(session, /XCURSOR_SIZE=32/);
  assert.ok(session.indexOf("XCURSOR_THEME=DAK-Alive") < session.indexOf('"$COMPOSITOR" &'));
});
