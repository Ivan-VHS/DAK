import { readFileSync, existsSync } from "node:fs";
import { resolve } from "node:path";

const root = process.cwd();
const failures = [];
const fail = (message) => failures.push(message);
const check = (condition, message) => { if (!condition) fail(message); };

function readJson(path) {
  try {
    return JSON.parse(readFileSync(resolve(root, path), "utf8"));
  } catch (error) {
    fail("Cannot read " + path + ": " + error.message);
    return null;
  }
}

const registryPath = "docs/GAUSS_SEA_CLAIM_REGISTRY.v1.json";
const schemaPath = "schemas/gauss-sea-claim-registry.v1.schema.json";
const theoryPath = "docs/GAUSS_SEA_THEORY.md";
const registry = readJson(registryPath);
const schema = readJson(schemaPath);

check(existsSync(resolve(root, theoryPath)), "Missing canonical theory document: " + theoryPath);
check(registry?.project === "Kaskad", "Registry project must be Kaskad");
check(registry?.discipline === "Gauss Sea", "Registry discipline must be Gauss Sea");
check(/^\d+\.\d+\.\d+$/.test(registry?.discipline_version ?? ""), "Invalid discipline version");
check(registry?.compatibility?.independent_from_k3 === true, "Gauss Sea must remain independent from K3 axiomatics");
check(typeof registry?.compatibility?.relation_to_k3 === "string" && registry.compatibility.relation_to_k3.length > 0, "Missing explicit K3 boundary");
check(registry?.source_of_truth === theoryPath, "Registry source of truth must point to the canonical theory document");

check(schema?.$schema === "https://json-schema.org/draft/2020-12/schema", "Expected JSON Schema draft 2020-12");
check(schema?.properties?.discipline?.const === "Gauss Sea", "Schema discipline constant mismatch");
check(schema?.properties?.source_of_truth?.minLength === 1, "Schema must require a nonempty source of truth");
check(schema?.properties?.claims?.items?.additionalProperties === false, "Claim schema must reject unregistered fields");

const allowedStatuses = new Set(registry?.status_vocabulary ?? []);
const allowedKinds = new Set(["definition", "postulate", "operator", "theorem", "open_hypothesis", "open_problem", "counterexample", "model"]);
const claims = Array.isArray(registry?.claims) ? registry.claims : [];
const byId = new Map();

for (const claim of claims) {
  const id = typeof claim?.id === "string" ? claim.id : "";
  if (!/^GS-(DEF|AX|OP|THM|HYP|Q)-\d{3}$/.test(id)) {
    fail("Invalid claim ID: " + String(claim?.id));
  }
  if (byId.has(id)) fail("Duplicate claim ID: " + id);
  byId.set(id, claim);

  check(allowedKinds.has(claim?.kind), "Unknown claim kind on " + id);
  check(allowedStatuses.has(claim?.status), "Unknown status on " + id);
  check(typeof claim?.statement === "string" && claim.statement.trim().length >= 12, "Missing statement on " + id);
  check(typeof claim?.source === "string" && claim.source.length > 0, "Missing source on " + id);
  check(Array.isArray(claim?.dependencies), "Dependencies must be an array on " + id);
  check(new Set(claim?.dependencies ?? []).size === (claim?.dependencies ?? []).length, "Duplicate dependencies on " + id);
  check(typeof claim?.scope?.domain === "string" && claim.scope.domain.length > 0, "Missing scope domain on " + id);
  check(Array.isArray(claim?.scope?.assumptions), "Scope assumptions must be an array on " + id);

  if (claim?.kind === "theorem") {
    check(typeof claim.proof_reference === "string" && claim.proof_reference.length > 0, "Theorem has no proof reference: " + id);
  }

  const sourcePath = String(claim?.source ?? "").split("#")[0];
  if (sourcePath) check(existsSync(resolve(root, sourcePath)), "Missing source file for " + id + ": " + sourcePath);
}

for (const claim of claims) {
  for (const dependency of claim?.dependencies ?? []) {
    check(byId.has(dependency), "Unknown dependency " + dependency + " on " + claim.id);
  }
}

const visiting = new Set();
const visited = new Set();

function visit(id, chain = []) {
  if (visiting.has(id)) {
    fail("Dependency cycle: " + [...chain, id].join(" -> "));
    return;
  }
  if (visited.has(id)) return;

  visiting.add(id);
  const claim = byId.get(id);
  for (const dependency of claim?.dependencies ?? []) {
    if (byId.has(dependency)) visit(dependency, [...chain, id]);
  }
  visiting.delete(id);
  visited.add(id);
}

for (const id of byId.keys()) visit(id);

const theoremClaims = claims.filter((claim) => claim.kind === "theorem");
const openProblems = claims.filter((claim) => claim.kind === "open_problem");
const axioms = claims.filter((claim) => claim.kind === "postulate");
const definitions = claims.filter((claim) => claim.kind === "definition");

if (failures.length) {
  for (const failure of failures) console.error("FAIL:", failure);
  process.exitCode = 1;
} else {
  console.log(
    "Gauss Sea registry valid:",
    claims.length,
    "claims;",
    axioms.length,
    "model axioms;",
    definitions.length,
    "definitions;",
    theoremClaims.length,
    "theorem/import claims;",
    openProblems.length,
    "open problems;",
    visited.size,
    "dependency nodes; no cycles."
  );
}
