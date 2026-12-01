import test from "node:test";
import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";
import { validateToolchainManifest } from "../tools/validate_toolchain_conformance.mjs";

const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), "..");
const manifest = JSON.parse(readFileSync(path.join(root, "federation/toolchain-conformance.v1.json"), "utf8"));

test("candidate upstream references are complete and immutable", () => {
  const result = validateToolchainManifest(manifest);
  assert.equal(result.ok, true, result.errors.join("\n"));
});

test("SYSV64 cannot be silently treated as DABI64", () => {
  const altered = structuredClone(manifest);
  altered.abi_boundary.direct_object_load_allowed = true;
  assert.ok(validateToolchainManifest(altered).errors.some((message) => message.includes("ABI boundary")));
});

test("Reaper plans and target profiles never grant device capabilities", () => {
  const altered = structuredClone(manifest);
  altered.authority.plan_ir_grants_capabilities = true;
  assert.ok(validateToolchainManifest(altered).errors.some((message) => message.includes("capability authority")));
});

test("Repository OS keeps engineering and package repositories distinct", () => {
  const altered = structuredClone(manifest);
  altered.repository_os.engineering_repository_is_package_repository = true;
  assert.ok(validateToolchainManifest(altered).errors.some((message) => message.includes("Repository OS lifecycle")));
});

test("upstream contracts remain candidates until their mainline revisions are pinned", () => {
  const altered = structuredClone(manifest);
  altered.candidate_upstream[0].status = "adopted";
  assert.ok(validateToolchainManifest(altered).errors.some((message) => message.includes("incorrectly marked adopted")));
});
