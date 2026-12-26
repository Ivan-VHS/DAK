import test from "node:test";
import assert from "node:assert/strict";
import {
  loadSystemFabric,
  renderSystemFabric,
  validateSystemFabricSources
} from "../desktop/system-fabric.mjs";

const repository = (overrides = {}) => ({
  id: "reaper",
  repository: "Ivan-VHS/Reaper",
  url: "https://github.com/Ivan-VHS/Reaper.git",
  default_branch: "main",
  pinned_commit: "a".repeat(40),
  object_format: "sha1",
  path: "source-portfolio/Reaper",
  license: "Apache-2.0",
  domain: "language-and-toolchain",
  responsibility: "Compiler and language tooling.",
  runtime_boundary: "User-space language and developer tooling.",
  build_system: "CMake / C17",
  auto_build: false,
  auto_execute: false,
  inventory: { tree_entries: 12, tracked_files: 8, tracked_bytes: 2048, hidden_files: 2 },
  ...overrides
});

const sources = () => ({
  portfolio: {
    schema: "dak.source-portfolio.v4",
    version: 4,
    repositories: [repository()]
  },
  capabilities: {
    schema: "ivan-vhs.system-capabilities.v1",
    version: 1,
    adoption_rules: {
      allowed_statuses: ["implemented", "partial", "planned", "not_applicable", "not_assessed"]
    },
    source_groups: [{ id: "security-policy", title: "Security" }],
    controls: [{
      id: "security-trust",
      source_group: "security-policy",
      status: "partial",
      assessment: "Capability checks exist; kernel enforcement is incomplete.",
      evidence: ["docs/SECURITY.md"],
      verification: ["tests/security.test.mjs"],
      limitations: ["Browser preferences are not OS enforcement."]
    }]
  },
  apps: {
    schema: "dak.mora.system-apps.v1",
    version: 1,
    runtime: "browser-desktop-panel",
    native_process_launch: "not-implemented",
    apps: [{
      id: "mora-control-center",
      name: "Control Center",
      category: "system",
      description: "Local shell settings.",
      panel: "desktop/system-apps.js#mora-control-center",
      maturity: "host-browser-surface"
    }]
  }
});

test("validates the three authoritative catalogues and computes portfolio totals", () => {
  const value = validateSystemFabricSources(sources());
  assert.equal(value.summary.repositories, 1);
  assert.equal(value.summary.trackedFiles, 8);
  assert.equal(value.summary.trackedBytes, 2048);
  assert.equal(value.summary.controls, 1);
  assert.equal(value.summary.applications, 1);
});

test("rejects source trees that could be built or executed automatically", () => {
  const value = sources();
  value.portfolio.repositories[0].auto_execute = true;
  assert.throws(() => validateSystemFabricSources(value), /небезопасный источник/);
});

test("rejects a commit identifier that does not match its object format", () => {
  const value = sources();
  value.portfolio.repositories[0].pinned_commit = "abc";
  assert.throws(() => validateSystemFabricSources(value), /небезопасный источник/);
});

test("rejects duplicate repository identifiers", () => {
  const value = sources();
  value.portfolio.repositories.push(repository({ repository: "Ivan-VHS/Other", url: "https://github.com/Ivan-VHS/Other.git" }));
  assert.throws(() => validateSystemFabricSources(value), /повторяющийся ID/);
});

test("rejects path traversal in evidence records", () => {
  const value = sources();
  value.capabilities.controls[0].evidence = ["../../private.txt"];
  assert.throws(() => validateSystemFabricSources(value), /область готовности/);
});

test("rejects status values outside the readiness contract", () => {
  const value = sources();
  value.capabilities.controls[0].status = "looks-good";
  assert.throws(() => validateSystemFabricSources(value), /область готовности/);
});

test("rejects catalogues that claim native process launch is implemented", () => {
  const value = sources();
  value.apps.native_process_launch = "implemented";
  assert.throws(() => validateSystemFabricSources(value), /каталог приложений Mora/);
});

test("loads the three same-origin catalogues without executing project code", async () => {
  const value = sources();
  const requested = [];
  const loaded = await loadSystemFabric(async (url, options) => {
    requested.push({ url: url.pathname, options });
    const key = url.pathname.endsWith("repositories.v4.json")
      ? "portfolio"
      : url.pathname.endsWith("system-capabilities.v1.json") ? "capabilities" : "apps";
    return { ok: true, json: async () => value[key] };
  });
  assert.equal(requested.length, 3);
  assert.ok(requested.every((item) => item.options.method === "GET"));
  assert.ok(requested.every((item) => item.options.credentials === "same-origin"));
  assert.ok(requested.every((item) => item.options.cache === "no-store"));
  assert.equal(loaded.summary.applications, 1);
});

test("reports a failed source fetch instead of presenting stale success", async () => {
  await assert.rejects(
    () => loadSystemFabric(async () => ({ ok: false, status: 503 })),
    /HTTP 503/
  );
});

test("renders repository, application and readiness layers with escaped source text", () => {
  const value = sources();
  value.portfolio.repositories[0].responsibility = "<script>alert(1)</script>";
  const html = renderSystemFabric(validateSystemFabricSources(value), { loadedAt: "2026-12-27T00:00:00Z" });
  assert.match(html, /Source portfolio/);
  assert.match(html, /Mora experience/);
  assert.match(html, /Readiness ledger/);
  assert.match(html, /&lt;script&gt;alert\(1\)&lt;\/script&gt;/);
  assert.doesNotMatch(html, /<script>alert\(1\)<\/script>/);
  assert.match(html, /Обновить реестры/);
});

test("renders a visible retry state if a catalogue cannot be loaded", () => {
  const html = renderSystemFabric(null, { error: "portfolio: HTTP 404." });
  assert.match(html, /Единая карта пока не загружена/);
  assert.match(html, /portfolio: HTTP 404/);
  assert.match(html, /refresh-fabric/);
});
