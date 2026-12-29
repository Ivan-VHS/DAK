import { createHash } from 'node:crypto';
import { readFile, writeFile } from 'node:fs/promises';
import { existsSync } from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
const registryPath = path.join(root, 'docs', 'STRUCTURAL_CLAIM_REGISTRY.v1.json');
const graphPath = path.join(root, 'docs', 'STRUCTURAL_CLAIM_DEPENDENCY_GRAPH.v1.json');
const writeMode = process.argv.includes('--write');
const checkMode = process.argv.includes('--check') || !writeMode;

function fail(message) {
  console.error('KASKAD-SIT-GRAPH ERROR: ' + message);
  process.exitCode = 1;
}

function gitBlobSha(text) {
  const body = Buffer.from(text, 'utf8');
  const header = Buffer.from('blob ' + body.length + String.fromCharCode(0), 'utf8');
  return createHash('sha1').update(header).update(body).digest('hex');
}

async function main() {
  if (writeMode && process.argv.includes('--check')) {
    fail('use either --write or --check');
    return;
  }

  let registryText;
  let registry;
  try {
    registryText = await readFile(registryPath, 'utf8');
    registry = JSON.parse(registryText);
  } catch (error) {
    fail('cannot read or parse the canonical structural claim registry: ' + error.message);
    return;
  }

  if (registry.theory_id !== 'KASKAD-SIT' || registry.schema_version !== '1.0.0') {
    fail('unexpected theory identifier or registry schema version');
    return;
  }

  const claims = registry.claims;
  if (!Array.isArray(claims)) {
    fail('registry must contain a claims array');
    return;
  }

  const byId = new Map();
  const duplicateIds = [];
  const outgoing = new Map();
  const indegree = new Map();

  for (const claim of claims) {
    if (!claim || typeof claim.id !== 'string' || !claim.id) {
      fail('every claim must have a non-empty id');
      continue;
    }
    if (byId.has(claim.id)) duplicateIds.push(claim.id);
    byId.set(claim.id, claim);
    outgoing.set(claim.id, []);
    indegree.set(claim.id, 0);
  }

  if (duplicateIds.length) {
    fail('duplicate claim ids: ' + duplicateIds.join(', '));
    return;
  }

  const edges = [];
  const missing = [];
  for (const claim of claims) {
    const dependencies = claim.dependencies ?? [];
    if (!Array.isArray(dependencies)) {
      fail(claim.id + ': dependencies must be an array');
      continue;
    }
    const local = new Set();
    for (const dependency of dependencies) {
      if (local.has(dependency)) fail(claim.id + ': duplicate dependency ' + dependency);
      local.add(dependency);
      if (!byId.has(dependency)) {
        missing.push({ claim_id: claim.id, dependency_id: dependency });
        continue;
      }
      edges.push({
        from: dependency,
        to: claim.id,
        relation: 'registry_dependency_reference'
      });
      outgoing.get(dependency).push(claim.id);
      indegree.set(claim.id, indegree.get(claim.id) + 1);
    }
  }

  if (process.exitCode || missing.length) {
    fail('invalid dependency references: ' + JSON.stringify(missing));
    return;
  }

  const ready = claims.map(claim => claim.id).filter(id => indegree.get(id) === 0);
  const topologicalOrder = [];
  while (ready.length) {
    const current = ready.shift();
    topologicalOrder.push(current);
    for (const dependent of outgoing.get(current)) {
      indegree.set(dependent, indegree.get(dependent) - 1);
      if (indegree.get(dependent) === 0) ready.push(dependent);
    }
  }

  if (topologicalOrder.length !== claims.length) {
    const blocked = [...indegree].filter(([, degree]) => degree > 0).map(([id]) => id);
    fail('dependency graph contains a cycle or cycle-blocked nodes: ' + blocked.join(', '));
    return;
  }

  const statusCounts = {};
  for (const claim of claims) {
    const status = claim.evidence_status ?? 'not_recorded';
    statusCounts[status] = (statusCounts[status] ?? 0) + 1;
  }

  const fanout = [...outgoing].map(([id, dependents], order) => ({
    claim_id: id,
    dependent_count: dependents.length,
    order
  }))
    .sort((a, b) => b.dependent_count - a.dependent_count || a.order - b.order)
    .slice(0, 10)
    .map(({ claim_id, dependent_count }) => ({ claim_id, dependent_count }));

  const graph = {
    schema_version: '1.0.0',
    graph_id: 'KASKAD-SIT-CLAIM-DEPENDENCY-GRAPH',
    theory_id: registry.theory_id,
    theory: registry.theory,
    theory_version: registry.theory_version,
    source_registry_path: 'docs/STRUCTURAL_CLAIM_REGISTRY.v1.json',
    source_registry_blob_sha: gitBlobSha(registryText),
    edge_convention: 'from is the dependency; to is the dependent claim',
    node_count: claims.length,
    edge_count: edges.length,
    nodes: claims.map(claim => ({
      id: claim.id,
      kind: claim.kind,
      evidence_status: claim.evidence_status,
      source: claim.source,
      proof_reference: claim.proof_reference
    })),
    edges,
    topological_order: topologicalOrder,
    validation: {
      unique_node_ids: true,
      every_edge_endpoint_exists: true,
      acyclic: true,
      topological_order_valid: topologicalOrder.length === claims.length,
      missing_dependencies: [],
      cycle_blocked_nodes: [],
      status_counts: statusCounts,
      highest_dependency_fanout: fanout
    },
    limitations: [
      'The graph is derived only from dependencies explicitly listed in the KASKAD-SIT claim registry.',
      'Each edge records a registry dependency reference; the graph does not infer semantic proof roles.',
      'Acyclicity of this finite graph does not establish correctness of a proof or consistency of the theory.',
      'Evidence statuses are copied without promotion or reinterpretation.'
    ]
  };

  const expected = JSON.stringify(graph, null, 2) + String.fromCharCode(10);
  if (writeMode) {
    await writeFile(graphPath, expected, 'utf8');
    console.log('KASKAD-SIT CLAIM GRAPH WRITTEN');
  } else if (checkMode) {
    let actual;
    try {
      actual = await readFile(graphPath, 'utf8');
    } catch {
      fail('derived graph is missing; run with --write');
      return;
    }
    if (actual !== expected) {
      fail('derived graph is stale; regenerate with --write');
      return;
    }
    console.log('KASKAD-SIT CLAIM GRAPH OK');
  }

  console.log('Nodes: ' + graph.node_count);
  console.log('Edges: ' + graph.edge_count);
  console.log('Missing dependencies: 0');
  console.log('Cycles: 0');
  console.log('Topological order: ' + graph.topological_order.length + ' nodes');
}

main().catch(error => fail(error && error.stack ? error.stack : String(error)));
