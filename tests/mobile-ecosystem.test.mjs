import test from "node:test";
import assert from "node:assert/strict";
import { readFile } from "node:fs/promises";

const catalog = JSON.parse(await readFile(new URL("../mobile-dak/integrations.v1.json", import.meta.url), "utf8"));

test("DAK ANTHEM mobile catalogue declares its shared contract", () => {
  assert.equal(catalog.schema, "dak-anthem.ecosystem.v1");
  assert.equal(catalog.contract, "dak-anthem.mobile.v1");
  assert.equal(catalog.version, 1);
  assert.equal(catalog.primary_shell, "DAK ANTHEM");
});

test("every target profile is explicit and keeps native privileges outside the web shell", () => {
  for (const target of ["dak_anthem", "android", "ios", "linux_mobile"]) {
    assert.ok(catalog.platforms[target], `missing target profile: ${target}`);
    assert.equal(typeof catalog.platforms[target].delivery, "string");
    assert.equal(typeof catalog.platforms[target].status, "string");
  }
  assert.match(catalog.platforms.dak_anthem.notes, /trusted native host/i);
});

test("project entries have unique IDs and traceable source adapters", () => {
  const ids = catalog.apps.map((app) => app.id);
  assert.equal(new Set(ids).size, ids.length);
  assert.equal(catalog.apps.length, 9);
  for (const app of catalog.apps) {
    assert.ok(app.name);
    assert.ok(app.capability);
    assert.ok(["contract-defined", "reference-contract-existing"].includes(app.status));
    assert.match(app.repoUrl, /^https:\/\/github\.com\/Ivan-VHS\//);
    assert.match(app.adapterUrl, /^https:\/\/github\.com\/Ivan-VHS\/.+\/integrations\/dak-anthem\/adapter\.v1\.json$/);
  }
});
