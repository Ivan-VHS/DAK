import test from "node:test";
import assert from "node:assert/strict";
import { pulseStatus, validateOverview } from "../desktop/moontreach-center.mjs";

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


test("keeps the global pulse unknown when native telemetry is missing", () => {
  const status = pulseStatus(null, "Host unavailable");
  assert.equal(status.state, "unknown");
  assert.equal(status.label, "НЕТ СИГНАЛА");
  assert.equal(status.score, "—");
});

test("maps native health state, score and component attention into the pulse", () => {
  const value = good();
  value.system.overall_state = "degraded";
  value.system.health_score = 84;
  value.components[0].state = "degraded";

  const status = pulseStatus(value);
  assert.equal(status.state, "degraded");
  assert.equal(status.label, "ЕСТЬ ПРЕДУПРЕЖДЕНИЯ");
  assert.equal(status.score, "84%");
  assert.match(status.detail, /1 предупреждений/);
});

test("does not invent an overall status when the Host omitted it", () => {
  const value = good();
  delete value.system.overall_state;

  const status = pulseStatus(value);
  assert.equal(status.state, "unknown");
  assert.equal(status.label, "НЕТ ОЦЕНКИ");
});
