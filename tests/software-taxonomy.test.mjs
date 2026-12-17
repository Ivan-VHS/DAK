import test from "node:test";
import assert from "node:assert/strict";
import path from "node:path";
import { fileURLToPath } from "node:url";
import { spawnSync } from "node:child_process";

import {
    loadSoftwareTaxonomy,
    validateSoftwareTaxonomy
} from "../tools/validate_software_taxonomy.mjs";

const ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), "..");
const VALID = loadSoftwareTaxonomy(ROOT);

test("the taxonomy contains 32 categories across the five canonical layers", () => {
    assert.deepEqual(validateSoftwareTaxonomy(VALID.registry, { schema: VALID.schema, reaperSource: VALID.reaperSource }), []);
    assert.equal(VALID.registry.software_types.length, 32);
    assert.deepEqual(VALID.registry.layers.map(layer => layer.id), [
        "boot-hardware-virtualization",
        "kernel-and-system-services",
        "toolchain-and-verification",
        "shell-graphics-data-and-network",
        "user-applications-and-games"
    ]);
    assert.deepEqual(VALID.registry.layers.map(layer =>
        VALID.registry.software_types.filter(item => item.layer_id === layer.id).length
    ), [4, 6, 8, 7, 7]);
});

test("the Reaper catalogue exactly matches JSON IDs, layers, maturity and order", () => {
    const errors = validateSoftwareTaxonomy(VALID.registry, {
        schema: VALID.schema,
        reaperSource: VALID.reaperSource
    });
    assert.deepEqual(errors, []);
});

test("cross-language maturity drift is rejected", () => {
    const changedReaper = VALID.reaperSource.replace(
        '["build-system", "toolchain-and-verification", "implemented"]',
        '["build-system", "toolchain-and-verification", "planned"]'
    );
    const errors = validateSoftwareTaxonomy(VALID.registry, {
        schema: VALID.schema,
        reaperSource: changedReaper
    });
    assert.ok(errors.some(error => error.includes("Reaper catalogue must match the JSON registry")));
});

test("every category has a unique stable identity and ordinal", () => {
    const registry = structuredClone(VALID.registry);
    registry.software_types[1].id = registry.software_types[0].id;
    registry.software_types[4].ordinal = registry.software_types[3].ordinal;
    const errors = validateSoftwareTaxonomy(registry, { schema: VALID.schema, reaperSource: VALID.reaperSource });
    assert.ok(errors.some(error => error.includes("duplicates id")));
    assert.ok(errors.some(error => error.includes("duplicates ordinal")));
});

test("unknown layers and maturity states are rejected", () => {
    const registry = structuredClone(VALID.registry);
    registry.software_types[0].layer_id = "kernel-everything";
    registry.software_types[1].maturity = "shipped-and-done";
    const errors = validateSoftwareTaxonomy(registry, { schema: VALID.schema, reaperSource: VALID.reaperSource });
    assert.ok(errors.some(error => error.includes("layer_id")));
    assert.ok(errors.some(error => error.includes("maturity")));
});

test("evidence paths cannot escape the repository", () => {
    const registry = structuredClone(VALID.registry);
    registry.software_types[0].evidence_paths = ["../outside/source.c"];
    const errors = validateSoftwareTaxonomy(registry, { schema: VALID.schema, reaperSource: VALID.reaperSource });
    assert.ok(errors.some(error => error.includes("normalized repository-relative paths")));
});

test("the validator rejects missing categories and incomplete acceptance metadata", () => {
    const registry = structuredClone(VALID.registry);
    registry.software_types.pop();
    registry.software_types[0].next_gate = "";
    const errors = validateSoftwareTaxonomy(registry, { schema: VALID.schema, reaperSource: VALID.reaperSource });
    assert.ok(errors.some(error => error.includes("exactly 32")));
    assert.ok(errors.some(error => error.includes("next_gate")));
});

test("the CLI validates the checked-in taxonomy", () => {
    const script = path.join(ROOT, "tools/validate_software_taxonomy.mjs");
    const result = spawnSync(process.execPath, [script], { cwd: ROOT, encoding: "utf8" });
    assert.equal(result.status, 0, result.stderr);
    assert.match(result.stdout, /Validated 32 software types across 5 layers/);
});
