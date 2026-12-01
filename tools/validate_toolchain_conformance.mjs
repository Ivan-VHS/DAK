import { readFileSync } from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";

const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), "..");
const manifestPath = path.join(root, "federation/toolchain-conformance.v1.json");
const schemaPath = path.join(root, "schemas/toolchain-conformance.v1.schema.json");
const manifest = JSON.parse(readFileSync(manifestPath, "utf8"));
const schema = JSON.parse(readFileSync(schemaPath, "utf8"));
const errors = [];

function add(message) {
  errors.push(message);
}

function isRecord(value) {
  return value !== null && typeof value === "object" && !Array.isArray(value);
}

function exactKeys(value, keys) {
  return isRecord(value) && Object.keys(value).every((key) => keys.includes(key)) &&
    keys.every((key) => Object.prototype.hasOwnProperty.call(value, key));
}

export function validateToolchainManifest(value, schemaValue = schema) {
  const issues = [];
  const issue = (message) => issues.push(message);
  if (!exactKeys(value, ["schema", "version", "adoption_status", "candidate_upstream", "baseline_target", "abi_boundary", "authority", "repository_os"])) {
    issue("manifest has missing or unknown top-level fields");
    return { ok: false, errors: issues };
  }
  if (value.schema !== "duckos.toolchain-conformance.v1" || value.version !== "1.0.0" ||
      value.adoption_status !== "candidate-upstream-pull-requests") {
    issue("manifest must remain a v1.0.0 candidate until upstream merges are complete");
  }
  if (!Array.isArray(value.candidate_upstream)) {
    issue("candidate_upstream must be an array");
  } else {
    const ids = new Set();
    for (const item of value.candidate_upstream) {
      if (!exactKeys(item, ["contract_id", "repository", "branch", "commit", "pull_request", "contract_path", "schema_id", "status"])) {
        issue("upstream entry has missing or unknown fields");
        continue;
      }
      if (ids.has(item.contract_id)) issue("duplicate upstream contract id: " + item.contract_id);
      ids.add(item.contract_id);
      if (!["Ivan-VHS/Reaper", "Ivan-VHS/Pytyliki"].includes(item.repository) ||
          !/^[0-9a-f]{40}$/.test(item.commit) || !Number.isSafeInteger(item.pull_request) ||
          item.pull_request < 1 || typeof item.branch !== "string" || item.branch.length === 0 ||
          typeof item.contract_path !== "string" || item.contract_path.length === 0 ||
          typeof item.schema_id !== "string" || item.schema_id.length === 0 ||
          item.status !== "candidate") {
        issue("upstream entry is malformed or incorrectly marked adopted: " + item.contract_id);
      }
    }
    for (const required of ["reaper.plan-ir.v1", "pytyliki.abi-layout.v1", "pytyliki.target-profile.v1"]) {
      if (!ids.has(required)) issue("missing required upstream contract: " + required);
    }
  }
  if (!exactKeys(value.baseline_target, ["profile_id", "architecture", "data_model", "endianness", "calling_convention", "object_format", "execution_model", "allocator", "red_zone_bytes"]) ||
      value.baseline_target.profile_id !== "x86_64-sysv64-freestanding-noalloc" ||
      value.baseline_target.architecture !== "x86_64" || value.baseline_target.data_model !== "LP64" ||
      value.baseline_target.endianness !== "little" || value.baseline_target.calling_convention !== "sysv64" ||
      value.baseline_target.object_format !== "ELF64" || value.baseline_target.execution_model !== "freestanding" ||
      value.baseline_target.allocator !== "none" || value.baseline_target.red_zone_bytes !== 0) {
    issue("baseline target profile has drifted from x86_64 LP64 SYSV64 freestanding no_alloc");
  }
  if (!exactKeys(value.abi_boundary, ["object_abi", "kernel_abi", "direct_object_load_allowed", "abi_recompile_or_adapter_required"]) ||
      value.abi_boundary.object_abi !== "SYSV64" || value.abi_boundary.kernel_abi !== "DABI64" ||
      value.abi_boundary.direct_object_load_allowed !== false ||
      value.abi_boundary.abi_recompile_or_adapter_required !== true) {
    issue("SYSV64 and DABI64 must remain a non-transparent ABI boundary");
  }
  if (!exactKeys(value.authority, ["plan_ir_grants_capabilities", "target_profile_grants_capabilities", "capability_broker", "device_execution_requires_dak_adapter"]) ||
      value.authority.plan_ir_grants_capabilities !== false ||
      value.authority.target_profile_grants_capabilities !== false ||
      value.authority.capability_broker !== "duckos/security/capability_broker.rpr" ||
      value.authority.device_execution_requires_dak_adapter !== true) {
    issue("capability authority must remain in DAK and trusted adapters");
  }
  const repositoryOs = value.repository_os;
  if (!exactKeys(repositoryOs, ["engineering_repository_is_package_repository", "lifecycle", "artifact_evidence", "promotion_rule"]) ||
      repositoryOs.engineering_repository_is_package_repository !== false ||
      !Array.isArray(repositoryOs.lifecycle) ||
      repositoryOs.lifecycle.slice(0, 5).join("/") !== "source/build/package/artifact/publish" ||
      !Array.isArray(repositoryOs.artifact_evidence) ||
      !["source_commit", "plan_ir_schema", "abi_layout_schema", "target_profile", "output_sha256", "provenance"].every((item) => repositoryOs.artifact_evidence.includes(item)) ||
      typeof repositoryOs.promotion_rule !== "string" || repositoryOs.promotion_rule.length === 0) {
    issue("Repository OS lifecycle or artifact evidence is incomplete");
  }
  if (!isRecord(schemaValue) || schemaValue.properties?.schema?.const !== "duckos.toolchain-conformance.v1" ||
      schemaValue.additionalProperties !== false) {
    issue("toolchain conformance JSON Schema is missing or not strict");
  }
  return { ok: issues.length === 0, errors: issues };
}

const result = validateToolchainManifest(manifest);
if (!result.ok) {
  for (const message of result.errors) add(message);
  process.stderr.write(errors.join("\n") + "\n");
  process.exitCode = 1;
} else {
  process.stdout.write("DAK_TOOLCHAIN_CONFORMANCE_V1:PASS status=candidate\n");
}
