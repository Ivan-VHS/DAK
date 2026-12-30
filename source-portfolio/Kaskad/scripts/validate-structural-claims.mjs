import { readFile } from 'node:fs/promises';
import { existsSync } from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
const failures = [];
const registryPath = 'docs/STRUCTURAL_CLAIM_REGISTRY.v1.json';
const schemaPath = 'schemas/kaskad-structural-claim-registry.v1.schema.json';
const graphSchemaPath = 'schemas/kaskad-structural-claim-dependency-graph.v1.schema.json';
const sourcePath = 'docs/STRUCTURAL_INVARIANTS_AND_TRANSFORMATIONS.md';

function fail(message) {
  failures.push(message);
}

async function readJson(relativePath) {
  try {
    return JSON.parse(await readFile(path.resolve(root, relativePath), 'utf8'));
  } catch (error) {
    fail(relativePath + ': ' + error.message);
    return null;
  }
}

function isNonEmptyString(value) {
  return typeof value === 'string' && value.trim().length > 0;
}

async function main() {
  const [registry, schema, graphSchema, project] = await Promise.all([
    readJson(registryPath),
    readJson(schemaPath),
    readJson(graphSchemaPath),
    readJson('project-contract.json')
  ]);

  for (const file of [sourcePath, registryPath, schemaPath, graphSchemaPath]) {
    if (!existsSync(path.resolve(root, file))) fail('missing required structural theory artifact: ' + file);
  }

  if (!registry) return;
  if (registry.schema_version !== '1.0.0' ||
      registry.schema !== schemaPath ||
      registry.project !== 'Kaskad' ||
      registry.theory_id !== 'KASKAD-SIT' ||
      registry.theory_version !== '0.1.0') {
    fail('registry identity or version contract is inconsistent');
  }

  if (registry.source_document !== sourcePath) {
    fail('registry source_document must identify the canonical structural theory document');
  }

  if (registry.mathematical_profile?.k3_compatibility !==
      'separate_module_does_not_modify_K3_axioms_or_notation') {
    fail('KASKAD-SIT must remain explicitly separate from the K3 axiom system');
  }

  if (registry.mathematical_profile?.machine_checked_proof !== 'not_claimed' ||
      registry.review_policy?.proof_assistant !== 'no_machine_checked_proof_is_claimed') {
    fail('registry must not claim machine-checked proofs without proof artifacts');
  }

  if (!Array.isArray(registry.verification_protocol) ||
      registry.verification_protocol.length < 8 ||
      new Set(registry.verification_protocol).size !== registry.verification_protocol.length) {
    fail('verification_protocol must contain unique Cascade verification dimensions');
  }

  if (!Array.isArray(registry.claims) || registry.claims.length === 0) {
    fail('registry must contain claims');
    return;
  }

  const allowedKinds = new Set(['definition', 'axiom', 'theorem', 'hypothesis', 'counterexample']);
  const statusByKind = {
    definition: 'definition',
    axiom: 'axiom',
    theorem: 'proof_written_pending_independent_review',
    hypothesis: 'open_hypothesis',
    counterexample: 'counterexample'
  };
  const requiredVerificationKeys = [
    'typed_objects',
    'assumptions_and_domain',
    'dependency_graph',
    'notation_collisions',
    'labelled_unions_and_coincidences',
    'directed_multiplicities',
    'spectral_invariants',
    'involutions_and_symmetries',
    'edge_cases_and_counterexamples',
    'computational_scope',
    'independent_review'
  ];

  const ids = new Set();
  const byId = new Map();
  for (const claim of registry.claims) {
    if (!claim || !/^KSIT-(DEF|AX|THM|HYP|CTR)-[0-9]{3}$/.test(claim.id ?? '')) {
      fail('claim has invalid identifier: ' + String(claim?.id));
      continue;
    }
    if (ids.has(claim.id)) fail('duplicate claim identifier: ' + claim.id);
    ids.add(claim.id);
    byId.set(claim.id, claim);

    if (!allowedKinds.has(claim.kind)) fail(claim.id + ': unsupported claim kind');
    if (claim.evidence_status !== statusByKind[claim.kind]) {
      fail(claim.id + ': evidence status does not match its claim kind');
    }
    if (!isNonEmptyString(claim.statement) || claim.statement.length < 12) {
      fail(claim.id + ': statement is missing or too short');
    }
    if (claim.source !== sourcePath) fail(claim.id + ': source must point to the canonical theory document');
    if (!isNonEmptyString(claim.proof_reference)) fail(claim.id + ': proof_reference is required');
    if (!Array.isArray(claim.dependencies)) fail(claim.id + ': dependencies must be an array');

    if (claim.kind === 'theorem' || claim.kind === 'hypothesis' || claim.kind === 'counterexample') {
      const scope = claim.scope;
      if (!scope || !isNonEmptyString(scope.domain) ||
          !Array.isArray(scope.assumptions) || scope.assumptions.length === 0 ||
          !isNonEmptyString(scope.boundary)) {
        fail(claim.id + ': scope must declare domain, assumptions and boundary');
      }
    }

    if (claim.kind === 'theorem') {
      if (!claim.verification || !isNonEmptyString(claim.verification_note)) {
        fail(claim.id + ': theorem requires a Cascade verification passport');
      } else {
        for (const key of requiredVerificationKeys) {
          if (!isNonEmptyString(claim.verification[key])) {
            fail(claim.id + ': verification passport is missing ' + key);
          }
        }
        if (claim.independent_review !== 'not_recorded' ||
            claim.verification.independent_review !== 'not_recorded') {
          fail(claim.id + ': independent review cannot be claimed without reviewer provenance');
        }
      }
    }

    if (claim.kind === 'counterexample' && !isNonEmptyString(claim.witness)) {
      fail(claim.id + ': counterexample requires an explicit witness');
    }
  }

  for (const claim of registry.claims) {
    const deps = claim.dependencies ?? [];
    if (new Set(deps).size !== deps.length) fail(claim.id + ': duplicate dependency reference');
    for (const dep of deps) if (!byId.has(dep)) fail(claim.id + ': missing dependency ' + dep);
  }

  if (project) {
    const required = new Set(project.required_documents ?? []);
    for (const file of [
      sourcePath,
      registryPath,
      'docs/STRUCTURAL_CLAIM_DEPENDENCY_GRAPH.v1.json',
      schemaPath,
      graphSchemaPath,
      'scripts/validate-structural-claims.mjs',
      'scripts/generate-structural-claim-dependency-graph.mjs'
    ]) {
      if (!required.has(file)) fail('project-contract.json must require ' + file);
    }
    if (!(project.architecture_layers ?? []).includes('typed_structural_invariants_and_transformations')) {
      fail('project-contract.json must register the structural invariants layer');
    }
  }

  if (schema?.$schema !== 'https://json-schema.org/draft/2020-12/schema' ||
      schema?.properties?.theory_id?.const !== 'KASKAD-SIT') {
    fail('structural claim registry JSON Schema is invalid or misidentified');
  }
  if (graphSchema?.properties?.graph_id?.const !== 'KASKAD-SIT-CLAIM-DEPENDENCY-GRAPH') {
    fail('structural dependency graph JSON Schema is invalid or misidentified');
  }

  if (failures.length) {
    for (const failure of failures) console.error('KASKAD-SIT VALIDATION ERROR: ' + failure);
    process.exitCode = 1;
    return;
  }

  console.log('KASKAD-SIT STRUCTURAL CLAIM CONTRACT OK');
  console.log('Claims: ' + registry.claims.length);
  console.log('Theorems with Cascade verification passports: ' +
    registry.claims.filter(claim => claim.kind === 'theorem').length);
  console.log('Machine-checked proofs claimed: 0');
  console.log('Independent reviews recorded: 0');
}

main().catch(error => {
  console.error('KASKAD-SIT VALIDATION ERROR: ' + (error && error.stack ? error.stack : String(error)));
  process.exitCode = 1;
});
