import test from "node:test";
import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import { SUITE_GROUPS, SUITE_MODULES } from "../../mora/suite-catalog.mjs";

const readJson = (path) => JSON.parse(readFileSync(path, "utf8"));
const canonical = readJson("config/catalogs/duck-applications.v1.json");
const mora = readJson("src/mora/apps.json");
const suiteRegistry = readJson("src/mora/application-suites.v1.json");
const mobileText = readFileSync("src/mobile-dak/catalog/mobile-app-catalog.v1.json", "utf8");
const androidText = readFileSync("src/mobile-dak/android/app/src/main/assets/mobile-app-catalog.v1.json", "utf8");
const mobile = JSON.parse(mobileText);
const reaperManifest = readJson("config/source-portfolio/Reaper/reaper/apps/manifest.json");
const suiteById = new Map(suiteRegistry.suites.map((suite) => [suite.id, suite]));
const routeById = new Map(suiteRegistry.legacy_aliases.map((route) => [route.legacy_id, route]));

function findModule(id) {
  for (const suite of suiteRegistry.suites) {
    const module = suite.modules.find((entry) => entry.id === id);
    if (module) return { suite, module };
  }
  return null;
}

test("all 51 canonical DAK applications belong to a consolidated suite", () => {
  assert.equal(canonical.applications.length, 51);
  assert.equal(new Set(canonical.applications.map((app) => app.id)).size, 51);
  for (const app of canonical.applications) {
    const location = findModule(app.id);
    assert.ok(location, "missing canonical module: " + app.id);
    assert.ok(suiteById.has(location.suite.id));
    assert.equal(location.module.preserve_storage_key, app.id);
    assert.deepEqual(location.module.capabilities, app.capabilities, "capability drift: " + app.id);
    if (routeById.has(app.id)) assert.equal(routeById.get(app.id).suite_id, location.suite.id);
    else assert.equal(app.id, location.suite.id, "only a suite root may omit an alias: " + app.id);
  }
});

test("suite registry and legacy routes are unique and complete", () => {
  assert.equal(suiteRegistry.suites.length, 20);
  assert.equal(new Set(suiteRegistry.suites.map((suite) => suite.id)).size, 20);
  assert.equal(suiteRegistry.counts.total_modules, SUITE_MODULES.length);
  assert.equal(SUITE_MODULES.length, 184);
  assert.equal(SUITE_GROUPS.length, 20);
  const ids = suiteRegistry.legacy_aliases.map((route) => route.legacy_id);
  assert.equal(ids.length, 103);
  assert.equal(new Set(ids).size, ids.length);
  for (const route of suiteRegistry.legacy_aliases) {
    assert.ok(suiteById.has(route.suite_id), "unknown suite for " + route.legacy_id);
    assert.ok(findModule(route.module_id), "unknown target for " + route.legacy_id);
    assert.ok(route.preserve_storage_key);
  }
});

test("Reaper-generated navigation projection exactly matches the canonical suite registry", () => {
  assert.deepEqual(SUITE_GROUPS.map((group) => group.suite_id), suiteRegistry.suites.map((suite) => suite.id));
  for (const suite of suiteRegistry.suites) {
    const group = SUITE_GROUPS.find((entry) => entry.suite_id === suite.id);
    assert.ok(group);
    assert.deepEqual(group.items.map((item) => item[0]), suite.modules.map((module) => module.id));
  }
  assert.equal(new Set(SUITE_MODULES.map((module) => module.id)).size, SUITE_MODULES.length);
});

test("Mora launcher removes duplicate legacy rows but keeps their descriptors and routes", () => {
  const ids = mora.built_in_apps.map((app) => app.id);
  assert.equal(ids.length, 38);
  assert.equal(new Set(ids).size, 38);
  assert.equal(mora.legacy_duplicate_descriptors.length, 3);
  assert.equal(mora.launcher_policy, "suite-level-only");
  for (const app of mora.built_in_apps) {
    assert.equal(app.launcher_visibility, "module-only");
    assert.ok(suiteById.has(app.suite_id));
    assert.equal(app.legacy_route, true);
  }
});

test("Mora Belle and all Reaper tools are nested modules of larger suites", () => {
  const belle = suiteById.get("mora-belle");
  const reaper = suiteById.get("reaper-studio");
  assert.equal(belle.modules.filter((module) => module.kind === "mora-belle-module").length, 15);
  assert.equal(reaper.modules.filter((module) => module.kind === "reaper-tool").length, 20);
  assert.equal(reaperManifest.applications.length, 20);
});

test("all 13 owner repositories appear once as owner modules", () => {
  assert.equal(suiteRegistry.counts.owner_repositories, 13);
  const ownerModules = suiteRegistry.suites.flatMap((suite) => suite.modules).filter((module) => module.kind === "repository-workbench");
  assert.equal(ownerModules.length, 13);
  const expected = [
    "Ivan-VHS/DAK", "Ivan-VHS/Pytyliki", "Ivan-VHS/Reaper", "Ivan-VHS/OPlague",
    "Ivan-VHS/VentuSample", "Ivan-VHS/Kaskad", "Ivan-VHS/SAM", "Ivan-VHS/Potreby",
    "Ivan-VHS/DIND", "Ivan-VHS/Noi", "Ivan-VHS/Kungen", "Ivan-VHS/Builder-UPT",
    "Ivan-VHS/HopeYouRise"
  ].sort();
  assert.deepEqual(ownerModules.map((module) => module.owner_repository).sort(), expected);
  for (const module of ownerModules) assert.match(module.source_revision, /^[0-9a-f]{40,64}$/);
});

test("HopeYouRise remains a reusable engine and Potreby remains a separate game", () => {
  assert.equal(findModule("repo:hope-you-rise").module.status, "engine-contract-only");
  assert.match(findModule("repo:hope-you-rise").module.runtime_boundary, /Reusable game engine host bridge/);
  assert.equal(findModule("repo:potreby").module.status, "android-port-required");
  assert.equal(findModule("internal:entropy-relay").module.status, "android-port-required");
});

test("VentuSample remains the single audio/DSP production owner", () => {
  assert.equal(mobile.audioDspOwner, "Ivan-VHS/VentuSample");
  const ventu = findModule("repo:ventusample");
  assert.equal(ventu.suite.id, "ventusample-workstation");
  assert.equal(ventu.module.owner_repository, "Ivan-VHS/VentuSample");
  assert.equal(findModule("cockos").module.owner_repository, "Ivan-VHS/VentuSample");
  assert.equal(findModule("concrete-thump").module.owner_repository, "Ivan-VHS/VentuSample");
  assert.match(findModule("cockos").module.runtime_boundary, /No independent audio\/DSP engine/);
  assert.ok(mobile.runtimeGuarantees.some((rule) => /VentuSample is the exclusive audio\/DSP/i.test(rule)));
});

test("mobile catalogue contains only suite launchers and is identical in Android assets", () => {
  assert.equal(mobile.builtInApps.length, 20);
  assert.equal(mobile.applicationSuites.length, 20);
  assert.equal(mobile.repositoryWorkbenches.length, 0);
  assert.equal(mobile.internalProjects.length, 0);
  assert.equal(androidText, mobileText);
  assert.ok(mobile.runtimeGuarantees.some((rule) => /Suite discovery never grants capabilities and never starts a process/i.test(rule)));
  assert.ok(mobile.runtimeGuarantees.some((rule) => /Legacy application IDs open a nested module route/i.test(rule)));
});
