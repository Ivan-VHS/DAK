import test from "node:test";
import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import { validateFrameworkSystem } from "../scripts/validate-framework-mathematics.mjs";

const registry = JSON.parse(readFileSync(new URL("../docs/FRAMEWORK_SYSTEM.v1.json", import.meta.url), "utf8"));
const clone = () => structuredClone(registry);

test("validates the complete KFW registry", () => {
  const result = validateFrameworkSystem(registry);
  assert.deepEqual(result.errors, []);
  assert.equal(result.sourceOccurrences, 60);
  assert.equal(result.uniqueSourceTerms, 59);
  assert.equal(result.termCount, 59);
});

test("preserves all 20 source rows and all 60 occurrences", () => {
  const result = validateFrameworkSystem(registry);
  assert.equal(registry.source_vocabulary.rows.length, 20);
  assert.equal(result.sourceOccurrences, 60);
  assert.equal(result.uniqueSourceTerms, 59);
});

test("records only the actual repeated source term", () => {
  assert.deepEqual(registry.source_vocabulary.duplicate_counts, [
    { surface: "фреймпакет", occurrences: 2 }
  ]);
});

test("rejects an omitted source term", () => {
  const changed = clone();
  changed.terms = changed.terms.filter((item) => item.surface !== "фреймоматрица");
  assert.ok(validateFrameworkSystem(changed).errors.some((message) => message.includes("every unique source term")));
});

test("rejects duplicate canonical identifiers and surfaces", () => {
  const changed = clone();
  changed.terms[1].id = changed.terms[0].id;
  changed.terms[1].surface = changed.terms[0].surface;
  const result = validateFrameworkSystem(changed);
  assert.ok(result.errors.some((message) => message.includes("duplicate term id")));
  assert.ok(result.errors.some((message) => message.includes("duplicate canonical surface term")));
});

test("rejects dangling term relations", () => {
  const changed = clone();
  changed.relations.push({ from: "kfw-term-missing", to: "kfw-term-frame", kind: "invalid" });
  assert.ok(validateFrameworkSystem(changed).errors.some((message) => message.includes("unknown source term")));
});

test("rejects unregistered theorem dependencies", () => {
  const changed = clone();
  changed.theorems[0].depends_on.push("KFW-A-DOES-NOT-EXIST");
  assert.ok(validateFrameworkSystem(changed).errors.some((message) => message.includes("unknown axiom/law")));
});

test("rejects accidental coupling to K3 axioms or radix", () => {
  const changed = clone();
  changed.boundaries.k3_radix_changed = true;
  assert.ok(validateFrameworkSystem(changed).errors.some((message) => message.includes("KFW/K3 separation")));
});

test("rejects removal of explicit open proof obligations", () => {
  const changed = clone();
  changed.open_obligations = [];
  assert.ok(validateFrameworkSystem(changed).errors.some((message) => message.includes("open proof obligations")));
});
