import test from "node:test";
import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import { resolve } from "node:path";
import { PROJECTS, validateMesh } from "../tools/validate_ivan_vhs_mesh.mjs";

const registry = JSON.parse(readFileSync(
  resolve(process.cwd(), "federation/ivan-vhs-ecosystem-mesh.v1.json"), "utf8"
));

test("the registry covers all eight repositories and 28 directed links", () => {
  assert.deepEqual(validateMesh(registry), []);
  assert.equal(registry.projects.length, 8);
  assert.equal(registry.peer_links.length, 28);
});

test("every project consumes all seven other repositories exactly once", () => {
  for (const project of registry.projects) {
    const expected = PROJECTS.filter(id => id !== project.id).sort();
    assert.deepEqual([...project.consumes].sort(), expected);
  }
});

test("every directed pair exists once and has a reverse direction", () => {
  const pairs = new Set(registry.peer_links.map(link => \`\${link.from}->\${link.to}\`));
  assert.equal(pairs.size, 28);
  for (const from of PROJECTS) {
    for (const to of PROJECTS) {
      if (from !== to) {
        assert.ok(pairs.has(\`\${from}->\${to}\`), \`missing \${from}->\${to}\`);
        assert.ok(pairs.has(\`\${to}->\${from}\`), \`missing reverse \${to}->\${from}\`);
      }
    }
  }
});

test("a missing link is rejected", () => {
  const changed = structuredClone(registry);
  changed.peer_links.pop();
  assert.ok(validateMesh(changed).some(error => error.includes("missing directed link")));
});

test("duplicate links and self-links are rejected", () => {
  const duplicate = structuredClone(registry);
  duplicate.peer_links.push(structuredClone(duplicate.peer_links[0]));
  assert.ok(validateMesh(duplicate).some(error => error.includes("duplicate directed link")));

  const selfLink = structuredClone(registry);
  selfLink.peer_links[0].to = selfLink.peer_links[0].from;
  assert.ok(validateMesh(selfLink).some(error => error.includes("self-links")));
});

test("all project ownership and export references are explicit", () => {
  const changed = structuredClone(registry);
  changed.projects[0].ownership = "";
  assert.ok(validateMesh(changed).some(error => error.includes("ownership")));

  const missingReference = structuredClone(registry);
  missingReference.projects[0].exports[0].reference = "";
  assert.ok(validateMesh(missingReference).some(error => error.includes("owner reference")));
});

test("peer code, network polling and privileged effects stay disabled", () => {
  const changed = structuredClone(registry);
  changed.policy.kernel_loads_peer_code = true;
  assert.ok(validateMesh(changed).some(error => error.includes("kernel_loads_peer_code")));

  const polling = structuredClone(registry);
  polling.policy.background_polling = true;
  assert.ok(validateMesh(polling).some(error => error.includes("background_polling")));
});

test("runtime links cannot be called implemented without evidence-bearing revision", () => {
  const changed = structuredClone(registry);
  changed.peer_links[0].status = "implemented";
  assert.ok(validateMesh(changed).some(error => error.includes("cannot be promoted")));
});

test("shared contract ownership and end-to-end flow completeness are enforced", () => {
  const changed = structuredClone(registry);
  changed.shared_contracts[0].owner = "unknown";
  assert.ok(validateMesh(changed).some(error => error.includes("known owner")));

  const missingFlow = structuredClone(registry);
  missingFlow.end_to_end_flows[0].steps = [];
  assert.ok(validateMesh(missingFlow).some(error => error.includes("end-to-end flow")));
});
