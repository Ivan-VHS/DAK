import test from "node:test";
import assert from "node:assert/strict";
import { readFileSync } from "node:fs";

const readJson = (path) => JSON.parse(readFileSync(path, "utf8"));
const canonical = readJson("config/catalogs/duck-applications.v1.json");
const federation = readJson("config/federation/repositories.v5.json");
const shellCatalogText = readFileSync("src/mobile-dak/catalog/mobile-app-catalog.v1.json", "utf8");
const androidCatalogText = readFileSync("src/mobile-dak/android/app/src/main/assets/mobile-app-catalog.v1.json", "utf8");
const shellCatalog = JSON.parse(shellCatalogText);

test("all 51 canonical applications are discoverable in the mobile catalogue", () => {
  const canonicalIds = canonical.applications.map((app) => app.id);
  assert.equal(canonicalIds.length, 51);
  assert.equal(new Set(canonicalIds).size, 51);

  const builtIns = new Map(shellCatalog.builtInApps.map((app) => [app.id, app]));
  const internal = new Map(
    shellCatalog.internalProjects
      .filter((project) => typeof project.applicationId === "string")
      .map((project) => [project.applicationId, project]),
  );

  for (const app of canonical.applications) {
    const entry = builtIns.get(app.id) ?? internal.get(app.id);
    assert.ok(entry, `missing mobile entry for ${app.id}`);
    assert.deepEqual(entry.capabilities, app.capabilities, `capability drift: ${app.id}`);

    if (builtIns.has(app.id)) {
      assert.equal(entry.mobileStatus, "catalogue-only", `false readiness claim: ${app.id}`);
    } else {
      assert.equal(entry.mobileStatus, "mobile-port-required", `false readiness claim: ${app.id}`);
    }
  }
});

test("Android assets and the PWA catalogue are byte-identical", () => {
  assert.equal(androidCatalogText, shellCatalogText);
});

test("the portfolio contains all 11 source projects plus DAK and HopeYouRise", () => {
  const portfolio = shellCatalog.repositoryPortfolio;
  const expected = [
    ...federation.repositories.map((repo) => repo.repository),
    "Ivan-VHS/DAK",
    "Ivan-VHS/HopeYouRise",
  ].sort();
  const actual = portfolio.map((repo) => repo.repository).sort();

  assert.equal(federation.repositories.length, 11);
  assert.equal(portfolio.length, 13);
  assert.deepEqual(actual, expected);
  assert.equal(new Set(actual).size, 13);

  for (const repo of portfolio) {
    assert.match(repo.sourceRevision, /^[0-9a-f]{40,64}$/);
    assert.equal(repo.automaticBuild, false);
    assert.equal(repo.automaticExecution, false);
    assert.ok(repo.mobileStatus && repo.mobileStatusLabel);
  }
});

test("every source repository has a mobile workbench or an explicit DAK host entry", () => {
  const workbenchRepos = new Set(shellCatalog.repositoryWorkbenches.map((repo) => repo.repository));
  const internalSourceRepos = new Set(
    shellCatalog.internalProjects.map((project) => project.sourceRepository).filter(Boolean),
  );
  for (const repo of federation.repositories) {
    assert.ok(
      workbenchRepos.has(repo.repository) || internalSourceRepos.has(repo.repository),
      `missing repository mobile workbench: ${repo.repository}`,
    );
  }
});

test("HopeYouRise remains an engine integration, not a game application", () => {
  const hyr = shellCatalog.repositoryPortfolio.find((repo) => repo.repository === "Ivan-VHS/HopeYouRise");
  const workbench = shellCatalog.repositoryWorkbenches.find((repo) => repo.repository === "Ivan-VHS/HopeYouRise");

  assert.equal(hyr.domain, "reusable-game-engine");
  assert.match(hyr.ownerRole, /not a standalone game/i);
  assert.match(workbench.summary, /reusable HopeYouRise engine, not a standalone game/i);
});

test("VentuSample is the exclusive audio/DSP production owner", () => {
  assert.equal(shellCatalog.audioDspOwner, "Ivan-VHS/VentuSample");
  const ventu = shellCatalog.repositoryPortfolio.find((repo) => repo.repository === shellCatalog.audioDspOwner);
  assert.match(ventu.integrationRole, /Exclusive audio\/DSP owner/i);
  assert.ok(shellCatalog.runtimeGuarantees.some((rule) => /VentuSample is the exclusive audio\/DSP/i.test(rule)));
});

test("mobile catalogue entries never grant privilege or start applications", () => {
  assert.ok(shellCatalog.runtimeGuarantees.some((rule) => /never grants capabilities or starts a process/i.test(rule)));
  assert.ok(shellCatalog.runtimeGuarantees.some((rule) => /explicit user confirmation/i.test(rule)));
  assert.ok(shellCatalog.repositoryPortfolio.every((repo) => repo.automaticExecution === false));
});
