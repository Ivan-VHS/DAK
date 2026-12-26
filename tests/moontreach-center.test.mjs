import test from "node:test";
import assert from "node:assert/strict";
import { readFile } from "node:fs/promises";
import { validateOverview, validateFabricCatalog, renderFabricCatalog } from "../desktop/moontreach-center.mjs";

const sha = (value) => value.repeat(40);
const good = () => ({
  schema: "dak.moontreach.control-center.v1",
  version: 1,
  observed_at: "2026-12-26T12:00:00Z",
  source: {
    connected: true,
    runtime: "native-host",
    capabilities: ["updates.select_channel", "updates.stage"]
  },
  system: { overall_state: "degraded" },
  components: [
    { id: "kernel", state: "healthy", risk_score: 4, last_check: "2026-12-26T11:55:00Z" }
  ],
  risks: [
    {
      id: "risk-1", title: "Memory pressure", severity: "medium",
      score: 31, confidence_percent: 72, probability_percent: 18,
      observed_at: "2026-12-26T11:55:00Z", signals: ["page-fault rate increased"]
    }
  ],
  improvements: [{ id: "improve-1", title: "Add scheduler regression", priority: "high", state: "queued" }],
  updates: {
    channel: "stable", channels: ["stable", "beta"], staged: false, rollback_ready: false,
    available: {
      version: "0.2.0", source_sha: sha("a"), artifact_sha256: "b".repeat(64),
      signature_verified: true, provenance_verified: true, target_profile_verified: true,
      qemu_boot_passed: true, rollback_test_passed: true
    }
  }
});

test("accepts a native-host overview snapshot", () => {
  const value = good();
  assert.equal(validateOverview(value), value);
});

test("rejects a browser preview masquerading as native telemetry", () => {
  const value = good();
  value.source.runtime = "browser";
  assert.throws(() => validateOverview(value), /нативный DAK Host/);
});

test("rejects unknown or duplicate Host capabilities", () => {
  const value = good();
  value.source.capabilities.push("updates.flash-firmware");
  assert.throws(() => validateOverview(value), /Host capabilities/);
});

test("rejects a component reference that is not in the system graph", () => {
  const value = good();
  value.improvements[0].component_id = "invented-subsystem";
  assert.throws(() => validateOverview(value), /очереди улучшений/);
});

test("rejects unknown component IDs", () => {
  const value = good();
  value.components[0].id = "made-up-driver";
  assert.throws(() => validateOverview(value), /Компонент неизвестен/);
});

test("rejects out-of-range forecast probability", () => {
  const value = good();
  value.risks[0].probability_percent = 101;
  assert.throws(() => validateOverview(value), /числом 0–100/);
});

test("rejects invalid artifact source SHA or digest", () => {
  const value = good();
  value.updates.available.source_sha = "not-a-sha";
  assert.throws(() => validateOverview(value), /некорректные SHA/);
});

test("rejects stale or malformed observation timestamps", () => {
  const value = good();
  value.observed_at = "not-a-date";
  assert.throws(() => validateOverview(value), /достоверное время/);
});


const readJson = async (path) => JSON.parse(await readFile(new URL(path, import.meta.url), "utf8"));
const [fabricCatalog, sourceRegistry] = await Promise.all([
  readJson("../desktop/federation-catalog.v1.json"),
  readJson("../federation/repositories.v4.json")
]);

test("System Fabric maps every pinned source repository exactly once", () => {
  assert.equal(validateFabricCatalog(fabricCatalog, sourceRegistry), fabricCatalog);
  assert.equal(fabricCatalog.modules.length, 8);
  assert.deepEqual(
    new Set(fabricCatalog.modules.map((module) => module.id)),
    new Set(sourceRegistry.repositories.map((repository) => repository.id))
  );
});

test("System Fabric rejects targets outside the canonical 13-component graph", () => {
  const invalid = structuredClone(fabricCatalog);
  invalid.modules[0].targets[0].component_id = "invented-service";
  assert.throws(() => validateFabricCatalog(invalid, sourceRegistry), /неизвестный слой/);
});

test("System Fabric rejects duplicate modules and missing upstream projects", () => {
  const duplicate = structuredClone(fabricCatalog);
  duplicate.modules[1].id = duplicate.modules[0].id;
  assert.throws(() => validateFabricCatalog(duplicate, sourceRegistry), /повторяется/);

  const incomplete = structuredClone(sourceRegistry);
  incomplete.repositories.pop();
  assert.throws(() => validateFabricCatalog(fabricCatalog, incomplete), /восемь проектов/);
});

test("System Fabric never enables implicit execution", () => {
  const invalid = structuredClone(fabricCatalog);
  invalid.modules[0].auto_execute = true;
  assert.throws(() => validateFabricCatalog(invalid, sourceRegistry), /политика исполнения/);
  invalid.modules[0].auto_execute = false;
  invalid.modules[0].execution_policy = "automatic";
  assert.throws(() => validateFabricCatalog(invalid, sourceRegistry), /политика исполнения/);
});

test("System Fabric v1 refuses adapter status without a verifiable evidence contract", () => {
  const invalid = structuredClone(fabricCatalog);
  invalid.modules[0].adapter_status = "host-connected";
  assert.throws(() => validateFabricCatalog(invalid, sourceRegistry), /политика исполнения/);
});

test("System Fabric renders pinned source records without claiming runtime connection", () => {
  const html = renderFabricCatalog(fabricCatalog, sourceRegistry, "reaper");
  assert.match(html, /Восемь проектов/);
  assert.match(html, /Reaper/);
  assert.match(html, /SOURCE · PRESENT/);
  assert.match(html, /Нативная связь не подтверждена/);
  assert.match(html, /auto_execute=false/);
  assert.doesNotMatch(html, /HOST ONLINE/);
});

test("System Fabric escapes registry text before placing it in the UI", () => {
  const altered = structuredClone(sourceRegistry);
  altered.repositories[0].responsibility = "<img src=x onerror=alert(1)>";
  const html = renderFabricCatalog(fabricCatalog, altered, "pytyliki");
  assert.match(html, /&lt;img src=x onerror=alert\(1\)&gt;/);
  assert.doesNotMatch(html, /<img src=x onerror/);
});
