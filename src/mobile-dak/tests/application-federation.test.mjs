import test from "node:test";
import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import { SUITE_GROUPS, SUITE_MODULES, SUITE_LEGACY_ALIASES } from "../../mora/suite-catalog.mjs";

const readJson = (path) => JSON.parse(readFileSync(path, "utf8"));
const canonical = readJson("config/catalogs/duck-applications.v1.json");
const mora = readJson("src/mora/apps.json");
const suiteRegistry = readJson("src/mora/application-suites.v1.json");
const mobileText = readFileSync("src/mobile-dak/catalog/mobile-app-catalog.v1.json", "utf8");
const androidText = readFileSync("src/mobile-dak/android/app/src/main/assets/mobile-app-catalog.v1.json", "utf8");
const mobile = JSON.parse(mobileText);
const html = readFileSync("src/mora/index.html", "utf8");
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

test("all 51 canonical DAK applications belong to a suite", () => {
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

test("the consolidated registry has 20 suites, 231 modules and 160 legacy routes", () => {
  assert.equal(suiteRegistry.suites.length, 20);
  assert.equal(new Set(suiteRegistry.suites.map((suite) => suite.id)).size, 20);
  assert.equal(suiteRegistry.counts.total_modules, 231);
  assert.equal(SUITE_MODULES.length, 231);
  assert.equal(SUITE_GROUPS.length, 20);
  const ids = suiteRegistry.legacy_aliases.map((route) => route.legacy_id);
  assert.equal(ids.length, 160);
  assert.equal(new Set(ids).size, ids.length);
  for (const route of suiteRegistry.legacy_aliases) {
    assert.ok(suiteById.has(route.suite_id), "unknown suite for " + route.legacy_id);
    assert.ok(findModule(route.module_id), "unknown target for " + route.legacy_id);
    assert.ok(route.preserve_storage_key);
  }
});


test("legacy routes preserve the old application address while opening the canonical module", () => {
  const systemTools = SUITE_LEGACY_ALIASES.find((route) => route.legacy_id === "system-tools");
  assert.ok(systemTools);
  assert.equal(systemTools.suite_id, "dak-system");
  assert.equal(systemTools.module_id, "dak.system-tools");
  assert.equal(systemTools.preserve_storage_key, "system-tools");
  assert.equal(SUITE_LEGACY_ALIASES.length, 160);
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

test("Mora legacy catalog is deduplicated without losing old descriptors", () => {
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

test("Mora Belle and Reaper's 20 internal utilities are nested modules", () => {
  assert.equal(suiteRegistry.counts.mora_belle_modules, 15);
  assert.equal(suiteById.get("reaper-studio").modules.filter((module) => module.kind === "reaper-tool").length, 20);
  assert.equal(reaperManifest.applications.length, 20);
});

test("all 13 source repositories remain represented as owner modules", () => {
  assert.equal(suiteRegistry.counts.owner_repositories, 13);
  const owners = suiteRegistry.suites.flatMap((suite) => suite.modules).filter((module) => module.kind === "repository-workbench");
  assert.equal(owners.length, 13);
  const expected = [
    "Ivan-VHS/DAK", "Ivan-VHS/Pytyliki", "Ivan-VHS/Reaper", "Ivan-VHS/OPlague",
    "Ivan-VHS/VentuSample", "Ivan-VHS/Kaskad", "Ivan-VHS/SAM", "Ivan-VHS/Potreby",
    "Ivan-VHS/DIND", "Ivan-VHS/Noi", "Ivan-VHS/Kungen", "Ivan-VHS/Builder-UPT",
    "Ivan-VHS/HopeYouRise"
  ].sort();
  assert.deepEqual(owners.map((module) => module.owner_repository).sort(), expected);
});

test("all Mora native apps, system services, providers and widgets are represented", () => {
  assert.equal(suiteRegistry.counts.mora_native_host_apps, 7);
  assert.equal(suiteRegistry.counts.mora_system_services, 15);
  assert.equal(suiteRegistry.counts.native_host_providers, 5);
  assert.equal(suiteRegistry.counts.widgets, 2);
  for (const id of ["hardware-monitor","driver-manager","gamepad-hardware","audio-routing","ai-inference","vm-center","frameforge-studio","kontexa"]) {
    assert.ok(findModule(id), "missing native/AI app " + id);
  }
  for (const id of [
    "service:intent-planner","service:capability-broker","service:atomic-updater","service:compat-runtime",
    "service:provenance-verifier","service:resource-scheduler","service:pwa-shell","service:theme-adapter",
    "service:extension-local-store","service:browser-file-inspector","service:rhythm-profile-store",
    "service:setup-preferences","service:desktop-optimizer","service:lco-digital-necropolis-api",
    "service:settings-center","provider:gpu-npu-observability","provider:driver-device-control",
    "provider:gamepad-provider","provider:audio-endpoint-routing","provider:local-ai-inference",
    "widget:kabon.expenses_today","widget:unify.device_status"
  ]) assert.ok(findModule(id), "missing service/provider/widget " + id);
});

test("all 35 Reaper project application folders are routed to a suite", () => {
  assert.equal(suiteRegistry.counts.reaper_project_applications, 35);
  const modules = suiteRegistry.suites.flatMap((suite) => suite.modules);
  const projectRoutes = modules.filter((module) => (module.integration_surfaces || []).includes("reaper-project-application") ||
    (module.integration_surfaces || []).includes("reaper-project-application-facade"));
  assert.equal(projectRoutes.length, 35);
  for (const id of [
    "reaper-app:chrono_synapse","reaper-app:document_forge","reaper-app:frameforge",
    "reaper-app:generative","reaper-app:lolo","reaper-app:repo_forge",
    "reaper-app:vhs_agent_code_helper","reaper-app:toolforge","reaper-app:web_surface_migration"
  ]) assert.ok(findModule(id), "missing Reaper product " + id);
});

test("HopeYouRise is an engine, while Potreby and ENTROPY RELAY are games", () => {
  assert.equal(findModule("repo:hope-you-rise").module.status, "engine-contract-only");
  assert.match(findModule("repo:hope-you-rise").module.runtime_boundary, /Reusable game engine host bridge/);
  assert.equal(findModule("repo:potreby").module.status, "android-port-required");
  assert.equal(findModule("internal:entropy-relay").module.status, "android-port-required");
});

test("VentuSample owns audio/DSP; DAK owns native endpoint routing", () => {
  assert.equal(mobile.audioDspOwner, "Ivan-VHS/VentuSample");
  assert.equal(findModule("repo:ventusample").module.owner_repository, "Ivan-VHS/VentuSample");
  assert.equal(findModule("cockos").module.owner_repository, "Ivan-VHS/VentuSample");
  assert.equal(findModule("concrete-thump").module.owner_repository, "Ivan-VHS/VentuSample");
  assert.equal(findModule("audio-routing").module.owner_repository, "Ivan-VHS/DAK");
  assert.match(findModule("audio-routing").module.runtime_boundary, /no DSP engine/i);
  assert.ok(mobile.runtimeGuarantees.some((rule) => /VentuSample is the exclusive audio\\/DSP/i.test(rule)));
});

test("home screen exposes only the DAK System and unified suite launcher", () => {
  const appTiles = [...html.matchAll(/<button class="app-tile/g)];
  assert.equal(appTiles.length, 2);
  assert.match(html, /data-app="duck-suite"/);
  assert.match(html, /data-app="dak-system"/);
});

test("mobile catalogue contains only suite launchers and is identical to Android assets", () => {
  assert.equal(mobile.builtInApps.length, 20);
  assert.equal(mobile.applicationSuites.length, 20);
  assert.equal(mobile.repositoryWorkbenches.length, 0);
  assert.equal(mobile.internalProjects.length, 0);
  assert.equal(androidText, mobileText);
  assert.equal(mobile.applicationRegistrySummary.suiteModuleCount, 231);
  assert.ok(mobile.runtimeGuarantees.some((rule) => /Suite discovery never grants capabilities and never starts a process/i.test(rule)));
  assert.ok(mobile.runtimeGuarantees.some((rule) => /Legacy application IDs open a nested module route/i.test(rule)));
});
