import test from "node:test";
import assert from "node:assert/strict";
import fs from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";
import { validateMatrix, validateTraceability } from "../tools/validate_traceability.mjs";

const ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), "..");
const matrix = JSON.parse(fs.readFileSync(path.join(ROOT, "evidence/requirements.v1.json"), "utf8"));

test("DAK kernel requirements are traced to implementation and positive/negative tests", () => {
  const result = validateTraceability(ROOT);
  assert.equal(result.requirementCount, 5);
  assert.ok(result.referencedTestCount >= 20);
});

test("unmapped tests block the traceability gate", () => {
  const changed = structuredClone(matrix);
  changed.requirements[0].tests.positive.pop();
  assert.throws(() => validateMatrix(changed, ROOT), /orphan test without a requirement/);
});

test("verified cannot be claimed without immutable CI evidence", () => {
  const changed = structuredClone(matrix);
  changed.requirements[0].status = "verified";
  assert.throws(() => validateMatrix(changed, ROOT), /verified status requires immutable run_url and commit_sha/);
});

test("duplicate requirement IDs are rejected", () => {
  const changed = structuredClone(matrix);
  changed.requirements[1].id = changed.requirements[0].id;
  assert.throws(() => validateMatrix(changed, ROOT), /duplicate requirement ID/);
});

test("multi-segment architecture requirement IDs are accepted", () => {
  const changed = structuredClone(matrix);
  changed.requirements[0].id = "DAK-X86-ARCH-GDT-002";
  assert.doesNotThrow(() => validateMatrix(changed, ROOT));
});

test("malformed multi-segment requirement IDs are rejected", () => {
  const changed = structuredClone(matrix);
  changed.requirements[0].id = "DAK-X86--001";
  assert.throws(() => validateMatrix(changed, ROOT), /invalid requirement ID/);
});
