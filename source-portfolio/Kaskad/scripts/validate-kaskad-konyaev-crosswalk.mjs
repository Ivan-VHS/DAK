import fs from "node:fs";
import path from "node:path";

const root = process.cwd();
const registryPath = path.join(root, "docs/KASKAD_KONYAEV_CROSSWALK.v1.json");
const registry = JSON.parse(fs.readFileSync(registryPath, "utf8"));

function assert(condition, message) {
  if (!condition) throw new Error(message);
}

const validStatuses = new Set([
  "DIRECT", "CONDITIONAL", "METHOD", "ANALOGY", "NO_DIRECT_BRIDGE"
]);
const familyIds = new Set();
const bridgeIds = new Set();
const documentPaths = new Set();

assert(registry.program_id === "KASKAD-KONYAEV-SYNTHESIS-1", "Unexpected program_id");
assert(registry.kaskad_snapshot.repository === "Ivan-VHS/Kaskad", "Unexpected source repository");
assert(registry.kaskad_snapshot.documentation_files === registry.kaskad_document_inventory.length,
  "Documentation count does not match the inventory");

for (const family of registry.konyaev_research_families) {
  assert(/^KNY-\d{2}$/.test(family.id), `Invalid research-family ID: ${family.id}`);
  assert(!familyIds.has(family.id), `Duplicate research-family ID: ${family.id}`);
  familyIds.add(family.id);
  assert(family.references.length > 0, `No reference URLs for ${family.id}`);
  for (const url of family.references) {
    assert(/^https?:\/\//.test(url), `Invalid reference URL in ${family.id}: ${url}`);
  }
}

for (const bridge of registry.bridges) {
  assert(/^B-\d{2}$/.test(bridge.id), `Invalid bridge ID: ${bridge.id}`);
  assert(!bridgeIds.has(bridge.id), `Duplicate bridge ID: ${bridge.id}`);
  bridgeIds.add(bridge.id);
  assert(validStatuses.has(bridge.status), `Invalid bridge status: ${bridge.id}`);
  assert(bridge.kaskad.length > 0 && bridge.konyaev.length > 0, `Unanchored bridge: ${bridge.id}`);
  for (const familyId of bridge.konyaev) {
    assert(familyIds.has(familyId), `Unknown Konyaev family ${familyId} in ${bridge.id}`);
  }
  assert(bridge.obligations.length > 0, `No proof obligations for ${bridge.id}`);
}

for (const item of registry.kaskad_document_inventory) {
  assert(!documentPaths.has(item.path), `Duplicate documentation path: ${item.path}`);
  documentPaths.add(item.path);
  assert(item.path.startsWith("docs/"), `Path escapes docs/: ${item.path}`);
  assert(item.bridge_ids.length > 0, `Document has no integration classification: ${item.path}`);
  for (const id of item.bridge_ids) {
    assert(bridgeIds.has(id), `Unknown bridge ${id} in ${item.path}`);
  }
  assert(fs.existsSync(path.join(root, item.path)), `Missing documented path: ${item.path}`);
}

assert(fs.existsSync(path.join(root, "docs/KASKAD_KONYAEV_MATHEMATICAL_SYNTHESIS.md")),
  "Missing mathematical synthesis document");
assert(fs.existsSync(path.join(root, "schemas/kaskad-konyaev-crosswalk.v1.schema.json")),
  "Missing JSON schema");
assert(registry.bridges.length >= 22, "Expected at least 22 bridges");
assert(registry.konyaev_research_families.length >= 16, "Expected at least 16 research families");

console.log(`OK: ${documentPaths.size} Kaskad documentation files, ${bridgeIds.size} bridges, ${familyIds.size} Konyaev research families.`);
console.log("All inventory paths exist; all bridges have source families and proof obligations.");
