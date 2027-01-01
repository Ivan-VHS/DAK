import test from "node:test";
import assert from "node:assert/strict";
import { readFileSync } from "node:fs";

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
  const apps = canonical.applications;
  assert.equal(apps.length, 51);
  assert.equal(new Set(apps.map((app) => app.id)).size, 51);

  for (const app of apps) {
    const location = findModule(app.id);
    assert.ok(location, `missing canonical module: ${app.id}`);
    assert.ok(suiteById.has(location.suite.id));
    assert.ok(location.module.preserve_storage_key === app.id || location.module.id === app.id);
    if (routeById.has(app.id)) {
      assert.equal(routeById.get(app.id).suite_id, location.suite.id);
    } else {
      assert.equal(app.id, location.suite.id, `only a suite root may omit a compatibility alias: ${app.id}`);
    }
    assert.deepEqual(location.module.capabilities, app.capabilities, `capability drift: ${app.id}`);
  }
});

test("suite registry has stable unique suite IDs and unique legacy routes", () => {
  assert.equal(suiteRegistry.suites.length, 20);
  assert.equal(new Set(suiteRegistry.suites.map((suite) => suite.id)).size, 20);
  const aliasIds = suiteRegistry.legacy_aliases.map((route) => route.legacy_id);
  assert.equal(aliasIds.length, suiteRegistry.counts.legacy_routes);
  assert.equal(new Set(aliasIds).size, aliasIds.length);

  for (const route of suiteRegistry.legacy_aliases) {
    assert.ok(suiteById.has(route.suite_id), `unknown target suite: ${route.legacy_id}`);
    assert.ok(findModule(route.module_id), `unknown module target: ${route.legacy_id}`);
    assert.equal(route.preserve_storage_key.length > 0, true);
  }
});

test("Mora legacy catalogue is de-duplicated while keeping removed descriptors", () => {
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

test("Mora Belle and Reaper toolkits are modules of larger suites", () => {
  const belle = suiteById.get("mora-belle");
  const reaper = suiteById.get("reaper-studio");
  assert.ok(belle);
  assert.ok(reaper);
  assert.equal(belle.modules.filter((module) => module.kind === "mora-belle-module").length, 15);
  assert.equal(reaper.modules.filter((module) => module.kind === "reaper-tool").length, reaperManifest.applications.length);
  assert.equal(reaperManifest.applications.length, 20);
});

test("all 13 owner repositories are modules under their owner suites", () => {
  assert.equal(suiteRegistry.counts.owner_repositories, 13);
  const ownerModules = suiteRegistry.suites.flatMap((suite) => suite.modules).filter((module) => module.kind === "repository-workbench");
  assert.equal(ownerModules.length, 13);
  const expected = [
    "Ivan-VHS/DAK", "Ivan-VHS/Pytyliki", "Ivan-VHS/Reaper", "Ivan-VHS/OPlague",
    "Ivan-VHS/VentuSample", "Ivan-VHS/Kaskad", "Ivan-VHS/SAM", "Ivan-VHS/Potreby",
    "Ivan-VHS/DIND", "Ivan-VHS/Noi", "Ivan-VHS/Kungen", "Ivan-VHS/Builder-UPT",
    "Ivan-VHS/HopeYouRise"
  ].sort();
  const actual = ownerModules.map((module) => module.owner_repository).sort();
  assert.deepEqual(actual, expected);
  for (const module of ownerModules) {
    assert.match(module.source_revision, /^[0-9a-f]{40,64}$/);
  }
});

test("HopeYouRise is a reusable game engine and Potreby remains a separate game", () => {
  const hyr = findModule("repo:hope-you-rise").module;
  const potreby = findModule("repo:potreby").module;
  assert.equal(hyr.status, "engine-contract-only");
  assert.match(hyr.runtime_boundary, /Reusable game engine host bridge/);
  assert.equal(potreby.status, "android-port-required");
  assert.notEqual(hyr.owner_repository, potreby.owner_repository);
});

test("VentuSample remains the sole audio/DSP owner", () => {
  assert.equal(suiteRegistry.launcher_policy.domain_ownership, "repository-owner-remains-authoritative");
  const ventu = findModule("repo:ventusample");
  assert.equal(ventu.suite.id, "ventusample-workstation");
  assert.match(ventu.module.owner_repository, /Ivan-VHS\/VentuSample/);
  assert.equal(mobile.audioDspOwner, "Ivan-VHS/VentuSample");
  assert.ok(mobile.runtimeGuarantees.some((rule) => /VentuSample is the exclusive audio\/DSP/i.test(rule)));
});

test("mobile catalogue contains suite launchers only and matches Android assets", () => {
  assert.equal(mobile.builtInApps.length, 20);
  assert.equal(mobile.applicationSuites.length, 20);
  assert.equal(mobile.repositoryWorkbenches.length, 0);
  assert.equal(mobile.internalProjects.length, 0);
  assert.equal(androidText, mobileText);
  assert.ok(mobile.runtimeGuarantees.some((rule) => /never grants capabilities and never starts a process/i.test(rule)));
  assert.ok(mobile.runtimeGuarantees.some((rule) => /legacy application IDs open a nested module route/i.test(rule)));
});
