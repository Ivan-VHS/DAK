import test from "node:test";
import assert from "node:assert/strict";
import { readFile } from "node:fs/promises";
import {
  MORA_COMMONS_APPS,
  MORA_COMMONS_CATEGORIES,
  MORA_COMMONS_POLICY,
  filterCommonsApps
} from "../commons-catalog.js";

const html = await readFile(new URL("../index.html", import.meta.url), "utf8");
const js = await readFile(new URL("../app.js", import.meta.url), "utf8");
const css = await readFile(new URL("../styles.css", import.meta.url), "utf8");
const serviceWorker = await readFile(new URL("../service-worker.js", import.meta.url), "utf8");
const registry = JSON.parse(await readFile(new URL("../../../mora/apps.json", import.meta.url), "utf8"));

test("Mora Commons keeps its 13 runnable base apps and adds sixteen specialist specifications", () => {
  assert.equal(MORA_COMMONS_APPS.length, 29);
  assert.equal(new Set(MORA_COMMONS_APPS.map((app) => app.id)).size, 29);
  assert.deepEqual(
    MORA_COMMONS_APPS.slice(0, 13).map((app) => app.name),
    ["Deskline", "Nuvault", "Daymark", "Lexora", "Voxera", "Wayline", "Sumora",
      "Pixora", "Nexcode", "Mnemo", "Calcora", "Paceforge", "Trailmark"]
  );
  assert.deepEqual(
    MORA_COMMONS_APPS.slice(13).map((app) => app.name),
    [
      "TorqueSpec", "Bore & Thread", "GarageBay Log", "Blade & Edge", "RigCheck",
      "IronCadence", "RoundTimer Pro", "RuckLedger", "Grip & Hang", "RecoveryLedger",
      "DeadReckon", "CampLoad", "WatchDesk", "MarginLine", "ColdStart", "Seamvault"
    ]
  );
  assert.equal(MORA_COMMONS_CATEGORIES.length, 13);
  const seamvault = MORA_COMMONS_APPS.find((app) => app.id === "seamvault");
  assert.equal(seamvault.category, "productivity");
  assert.equal(seamvault.runtime, undefined);
  assert.ok(seamvault.boundaries.some((item) => item.includes("does not authenticate the author")));
});

test("all catalogue entries belong to a task category and have useful specifications", () => {
  const categoryIds = new Set(MORA_COMMONS_CATEGORIES.map((category) => category.id));
  for (const app of MORA_COMMONS_APPS) {
    assert.ok(categoryIds.has(app.category), app.id + " has an unknown category");
    assert.ok(app.description.length > 20, app.id + " needs a useful description");
    assert.ok(app.capabilities.length >= 3, app.id + " needs an initial capability list");
    assert.ok(app.keywords.length >= 3, app.id + " needs search keywords");
  }
});

test("the original 13 local-first entries remain catalogue specifications", () => {
  const baseProducts = MORA_COMMONS_APPS.filter((app) => app.runtime === "local_browser");
  assert.equal(baseProducts.length, 13);
  assert.deepEqual(baseProducts.map((app) => app.category), MORA_COMMONS_CATEGORIES.map((category) => category.id));
  for (const app of baseProducts) {
    assert.ok(app.description.length > 20, app.id + " needs a useful specification");
    assert.ok(app.capabilities.length >= 3, app.id + " needs a capability list");
  }
});

test("search and category filters return the expected catalogue entries", () => {
  assert.deepEqual(filterCommonsApps("", "workshop").map((app) => app.id), [
    "torquespec", "bore-thread", "garagebay-log", "blade-edge", "rigcheck"
  ]);
  assert.ok(filterCommonsApps("затяжки").some((app) => app.id === "torquespec"));
  assert.ok(filterCommonsApps("бокс", "training").some((app) => app.id === "roundtimer-pro"));
  assert.equal(filterCommonsApps("несуществующий запрос").length, 0);
  assert.equal(filterCommonsApps("", "all").length, 29);
});

test("equal access is a product rule rather than a user segment", () => {
  assert.equal(MORA_COMMONS_POLICY.audience, "everyone");
  assert.equal(MORA_COMMONS_POLICY.genderSegmentation, false);
  assert.equal(MORA_COMMONS_POLICY.maturity, "13_local_first_apps_16_specialist_specs");
  assert.ok(MORA_COMMONS_POLICY.principles.some((rule) => rule.includes("Equal access")));
  assert.ok(MORA_COMMONS_POLICY.principles.some((rule) => rule.includes("No gender-based")));
  assert.ok(MORA_COMMONS_CATEGORIES.every((category) => !/men|women|мужчин|женщин/i.test(category.title)));
});

test("Mora shell includes an accessible and offline-cached Commons entry point", () => {
  assert.ok(html.includes('data-app="mora-commons"'));
  assert.ok(js.includes('case "mora-commons"'));
  assert.ok(js.includes("data-commons-search"));
  assert.ok(js.includes("data-commons-filters"));
  assert.ok(js.includes("data-commons-favorite"));
  assert.ok(js.includes("data-commons-launch"));
  assert.ok(css.includes(".commons-grid"));
  assert.ok(css.includes("@media (max-width:760px)"));
  assert.ok(serviceWorker.includes("./commons-catalog.js"));
  assert.ok(registry.built_in_apps.some((app) => app.id === "mora-commons"));
  assert.ok(registry.built_in_apps.some((app) => app.id === "seamvault"));
  assert.ok(html.includes('data-app="seamvault"'));
  assert.ok(js.includes("initializeSeamvaultPanel"));
  assert.ok(serviceWorker.includes("./seamvault.js"));
  assert.ok(serviceWorker.includes("./system-policy.json"));
  assert.ok(!serviceWorker.includes("./jora.js"));
  assert.ok(js.includes('import("./jora.js").catch(() => null)'));
  assert.ok(js.includes('import("./category-shell.js").catch(() => null)'));
});
