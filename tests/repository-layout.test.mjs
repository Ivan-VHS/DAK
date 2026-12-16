import test from "node:test";
import assert from "node:assert/strict";
import path from "node:path";
import { fileURLToPath } from "node:url";
import { spawnSync } from "node:child_process";

import {
    loadRepositoryLayout,
    validateRepositoryLayout
} from "../tools/validate_repository_layout.mjs";

const ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), "..");
const VALID = loadRepositoryLayout(ROOT);

test("the tracked repository layout matches real paths", () => {
    assert.deepEqual(validateRepositoryLayout(VALID.layout, {
        root: ROOT,
        schema: VALID.schema
    }), []);
});

test("the validator rejects path traversal", () => {
    const layout = structuredClone(VALID.layout);
    layout.entries[0].path = "../outside/README.md";
    const errors = validateRepositoryLayout(layout, { root: ROOT, schema: VALID.schema });
    assert.ok(errors.some(error => error.includes("normalized repository-relative path")));
});

test("the validator rejects duplicate entry IDs and paths", () => {
    const layout = structuredClone(VALID.layout);
    layout.entries.push({ ...layout.entries[0] });
    const errors = validateRepositoryLayout(layout, { root: ROOT, schema: VALID.schema });
    assert.ok(errors.some(error => error.includes("duplicates id")));
    assert.ok(errors.some(error => error.includes("duplicates path")));
});

test("planned subsystems require blockers and acceptance evidence", () => {
    const layout = structuredClone(VALID.layout);
    layout.planned_subsystems[0].blocked_by = [];
    const errors = validateRepositoryLayout(layout, { root: ROOT, schema: VALID.schema });
    assert.ok(errors.some(error => error.includes("blockers and acceptance evidence")));
});

test("the CLI succeeds on the checked-in registry", () => {
    const script = path.join(ROOT, "tools/validate_repository_layout.mjs");
    const result = spawnSync(process.execPath, [script], { cwd: ROOT, encoding: "utf8" });
    assert.equal(result.status, 0, result.stderr);
    assert.match(result.stdout, /Validated .* repository paths/);
});
