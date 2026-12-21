import test from "node:test";
import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import vm from "node:vm";

const read = path => readFileSync(new URL(path, import.meta.url), "utf8");
const contractSource = read("../desktop/experience-contract.js");
const shellSource = read("../desktop/shell-ux.js");
const appSource = read("../desktop/app.js");
const html = read("../desktop/index.html");
const css = read("../desktop/shell-ux.css");

function loadContract() {
  const context = {};
  context.window = context;
  context.globalThis = context;
  vm.runInNewContext(contractSource, context, { filename: "desktop/experience-contract.js" });
  return context.DAKExperienceContract;
}

test("experience preference script and shell entry points parse", () => {
  assert.doesNotThrow(() => new vm.Script(shellSource, { filename: "desktop/shell-ux.js" }));
  assert.doesNotThrow(() => new vm.Script(appSource, { filename: "desktop/app.js" }));
});

test("scheduled theme follows local day and night boundaries", () => {
  const contract = loadContract();
  const schedule = { theme: "auto", dayStart: "07:00", nightStart: "19:00" };
  assert.equal(contract.themeFor(schedule, new Date(2026, 0, 1, 12, 0)), "light");
  assert.equal(contract.themeFor(schedule, new Date(2026, 0, 1, 20, 0)), "dark");
  assert.equal(contract.themeFor({ theme: "light" }, new Date(2026, 0, 1, 23, 0)), "light");
});

test("scheduled theme supports a daytime window that crosses midnight", () => {
  const contract = loadContract();
  const schedule = { theme: "auto", dayStart: "20:00", nightStart: "06:00" };
  assert.equal(contract.themeFor(schedule, new Date(2026, 0, 1, 22, 0)), "light");
  assert.equal(contract.themeFor(schedule, new Date(2026, 0, 1, 12, 0)), "dark");
});

test("preference normalization rejects invalid values and bounds persisted state", () => {
  const contract = loadContract();
  const state = contract.normalizePreferences({
    version: 1,
    theme: "neon",
    dayStart: "29:90",
    zoom: 99,
    layout: "infinite",
    density: "giant",
    pinned: ["Reaper", "Reaper", "", 7, "x".repeat(81), "Pytyliki"]
  });
  assert.equal(state.version, 2);
  assert.equal(state.theme, "dark");
  assert.equal(state.dayStart, "07:00");
  assert.equal(state.zoom, 1.4);
  assert.equal(state.layout, "bento");
  assert.equal(state.density, "comfortable");
  assert.deepEqual(Array.from(state.pinned), ["Reaper", "Pytyliki"]);
});

test("workspace profiles select usable layout and density combinations", () => {
  const contract = loadContract();
  assert.deepEqual(
    JSON.parse(JSON.stringify(contract.profilePreset("code"))),
    { layout: "table", density: "compact", theme: "dark", reducedMotion: true }
  );
  assert.equal(contract.profilePreset("presentation").highContrast, true);
  assert.deepEqual(
    JSON.parse(JSON.stringify(contract.profilePreset("unknown"))),
    { layout: "bento", density: "comfortable" }
  );
});

test("Mora shell loads contract before the UX adapter and persists preference features", () => {
  const appAt = html.indexOf('src="app.js"');
  const contractAt = html.indexOf('src="experience-contract.js"');
  const uxAt = html.indexOf('src="shell-ux.js"');
  assert.ok(appAt >= 0 && appAt < contractAt && contractAt < uxAt);
  for (const value of ['data-layout', 'data-density', 'data-focus-mode', 'data-high-contrast']) {
    assert.ok(shellSource.includes(value), "missing state attribute " + value);
  }
  for (const layout of ['bento', 'feed', 'kanban', 'table']) {
    assert.ok(css.includes('data-layout="' + layout + '"'), "missing layout style " + layout);
  }
  assert.match(shellSource, /dak\.mora\.preferences\.v2/);
  assert.match(shellSource, /Ctrl K/);
});
