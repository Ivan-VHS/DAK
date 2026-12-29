import { createHash } from 'node:crypto';
import { readFile, writeFile } from 'node:fs/promises';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
const registryPath = path.join(root, 'docs', 'K3_CLAIM_REGISTRY.json');
const graphPath = path.join(root, 'docs', 'K3_CLAIM_DEPENDENCY_GRAPH.v1.json');
const writeMode = process.argv.includes('--write');
const checkMode = process.argv.includes('--check') || !writeMode;

function fail(message) {
  console.error('K3-DEPENDENCY-GRAPH ERROR: ' + message);
  process.exitCode = 1;
}

function gitBlobSha(text) {
  const body = Buffer.from(text, 'utf8');
  const header = Buffer.from('blob ' + body.length + String.fromCharCode(0), 'utf8');
  return createHash('sha1').update(header).update(body).digest('hex');
}

async function main() {
  if (writeMode && process.argv.includes('--check')) {
    fail('use either --write or --check, not both');
    return;
  }

  let registryText;
  let registry;
  try {
    registryText = await readFile(registryPath, 'utf8');
    registry = JSON.parse(registryText);
  } catch (error) {
    fail('cannot read or parse the canonical claim registry: ' + error.message);
    return;
  }

  const claims = registry.claims;
  if (!Array.isArray(claims)) {
    fail('claim registry must contain a claims array');
    return;
  }

  const byId = new Map();
  const orderIndex = new Map();
  const duplicateIds = [];
  for (let i = 0; i < claims.length; i += 1) {
    const claim = claims[i];
    if (!claim || typeof claim.id !== 'string' || claim.id.length === 0) {
      fail('every claim must have a non-empty id');
      continue;
    }
    if (byId.has(claim.id)) duplicateIds.push(claim.id);
    byId.set(claim.id, claim);
    orderIndex.set(claim.id, i);
  }

  if (duplicateIds.length > 0) {
    fail('duplicate claim ids: ' + duplicateIds.join(', '));
    return;
  }

  const edges = [];
  const missingDependencies = [];
  const outgoing = new Map(claims.map(claim => [claim.id, []]));
  const indegree = new Map(claims.map(claim => [claim.id, 0]));

  for (const claim of claims) {
    const dependencies = claim.dependencies ?? [];
    if (!Array.isArray(dependencies)) {
      fail(claim.id + ': dependencies must be an array');
      continue;
    }
    const seen = new Set();
    for (const dependency of dependencies) {
      if (seen.has(dependency)) fail(claim.id + ': duplicate dependency ' + dependency);
      seen.add(dependency);

      if (!byId.has(dependency)) {
        missingDependencies.push({ claim_id: claim.id, dependency_id: dependency });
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

  if (process.exitCode || missingDependencies.length > 0) {
    fail('dependency references are invalid: ' + JSON.stringify(missingDependencies));
    return;
  }

  const ready = claims.map(claim => claim.id).filter(id => indegree.get(id) === 0);
  const topologicalOrder = [];
  while (ready.length > 0) {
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

  const fanout = [...outgoing].map(([id, dependents]) => ({
    claim_id: id,
    dependent_count: dependents.length,
    order: orderIndex.get(id)
  })).sort((a, b) => b.dependent_count - a.dependent_count || a.order - b.order)
    .slice(0, 10)
    .map(({ claim_id, dependent_count }) => ({ claim_id, dependent_count }));

  const graph = {
    schema_version: '1.0.0',
    graph_id: 'KASKAD-K3-CLAIM-DEPENDENCY-GRAPH',
    theory: registry.theory,
    theory_version: registry.theory_version,
    source_registry_path: 'docs/K3_CLAIM_REGISTRY.json',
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
      'The graph is derived only from dependency references explicitly recorded in the K3 claim registry.',
      'The registry does not encode a semantic role for every dependency; each edge is therefore recorded as registry_dependency_reference.',
      'A topological order certifies acyclicity of this finite recorded graph, not correctness of any mathematical proof.',
      'Evidence statuses are copied without promotion or reinterpretation.'
    ]
  };

  const expected = JSON.stringify(graph, null, 2) + String.fromCharCode(10);

  if (writeMode) {
    await writeFile(graphPath, expected, 'utf8');
    console.log('K3-DEPENDENCY-GRAPH WRITTEN');
  } else if (checkMode) {
    let actual;
    try {
      actual = await readFile(graphPath, 'utf8');
    } catch {
      fail('derived graph is missing; run with --write');
      return;
    }
    if (actual !== expected) {
      fail('derived graph is stale; regenerate it with --write');
      return;
    }
    console.log('K3-DEPENDENCY-GRAPH OK');
  }

  console.log('Nodes: ' + graph.node_count);
  console.log('Edges: ' + graph.edge_count);
  console.log('Missing dependencies: 0');
  console.log('Cycles: 0');
  console.log('Topological order: ' + graph.topological_order.length + ' nodes');
}

main().catch(error => fail(error && error.stack ? error.stack : String(error)));
