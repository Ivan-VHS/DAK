import fs from "node:fs";
import path from "node:path";
import { execFileSync } from "node:child_process";

const root = process.cwd();
const manifestPath = path.join(root, "docs/LEIBNIZ_KASKAD_CROSSWALK.v1.json");
const manifest = JSON.parse(fs.readFileSync(manifestPath, "utf8"));

function assert(ok, message) {
  if (!ok) throw new Error(message);
}

function samePaths(actual, expected, label) {
  const a = [...actual].sort();
  const e = [...expected].sort();
  assert(a.length === e.length, label + " length mismatch: " + a.length + " vs " + e.length);
  for (let i = 0; i < a.length; i++) {
    assert(a[i] === e[i], label + " mismatch: " + a[i] + " vs " + e[i]);
  }
}

const validStatuses = new Set([
  "DIRECT", "CONDITIONAL", "METHOD", "ANALOGY", "NO_DIRECT_BRIDGE"
]);
const familyIds = new Set();
const bridgeIds = new Set();
const documentPaths = new Set();
const supportPaths = new Set();
const generated = new Set(manifest.generated_outputs);

assert(manifest.program_id === "KASKAD-LEIBNIZ-MATHEMATICAL-SYNTHESIS-1", "Unexpected program ID");
assert(manifest.kaskad_snapshot.repository === "Ivan-VHS/Kaskad", "Unexpected Kaskad repository");
assert(manifest.bridges.length === 20, "Expected 20 typed bridges");
assert(manifest.leibniz_research_families.length === 12, "Expected 12 Leibniz research families");

for (const family of manifest.leibniz_research_families) {
  assert(/^LBN-\d{2}$/.test(family.id), "Invalid Leibniz family ID: " + family.id);
  assert(!familyIds.has(family.id), "Duplicate Leibniz family: " + family.id);
  familyIds.add(family.id);
  assert(family.references.length > 0, "No references for " + family.id);
  for (const url of family.references) {
    assert(/^https?:\/\//.test(url), "Invalid URL in " + family.id + ": " + url);
  }
}

for (const bridge of manifest.bridges) {
  assert(/^LK-\d{2}$/.test(bridge.id), "Invalid bridge ID: " + bridge.id);
  assert(!bridgeIds.has(bridge.id), "Duplicate bridge ID: " + bridge.id);
  bridgeIds.add(bridge.id);
  assert(validStatuses.has(bridge.status), "Invalid bridge status: " + bridge.id);
  assert(bridge.leibniz.length > 0 && bridge.leibniz.every(id => familyIds.has(id)),
    "Unknown Leibniz family in " + bridge.id);
  assert(bridge.kaskad.length > 0 && bridge.obligations.length > 0, "Unanchored bridge: " + bridge.id);
  assert(new Set(bridge.kaskad).size === bridge.kaskad.length, "Duplicate Kaskad source in " + bridge.id);
  for (const source of bridge.kaskad) {
    assert(source.startsWith("docs/"), "Bridge source outside docs/: " + bridge.id + " -> " + source);
  }
}

for (const item of manifest.kaskad_document_inventory) {
  assert(item.path.startsWith("docs/"), "Documentation path outside docs/: " + item.path);
  assert(!documentPaths.has(item.path), "Duplicate documentation path: " + item.path);
  documentPaths.add(item.path);
  assert(item.bridge_ids.length > 0 && item.bridge_ids.every(id => bridgeIds.has(id)),
    "Unknown bridge in documentation inventory: " + item.path);
}

for (const item of manifest.support_artifact_inventory) {
  assert(!supportPaths.has(item.path), "Duplicate support artifact path: " + item.path);
  supportPaths.add(item.path);
  assert(item.bridge_ids.every(id => bridgeIds.has(id)),
    "Unknown bridge in support inventory: " + item.path);
}

const trackedPaths = execFileSync("git", ["ls-files", "-z"], {
  cwd: root,
  encoding: "utf8"
}).split("\0").filter(Boolean).sort();

for (const item of [...documentPaths, ...supportPaths]) {
  assert(trackedPaths.includes(item), "Missing inventoried path from git index: " + item);
}
for (const output of generated) {
  assert(trackedPaths.includes(output), "Missing generated output from git index: " + output);
}

const currentDocs = trackedPaths.filter(p =>
  p.startsWith("docs/") && /\.(md|json|ya?ml)$/.test(p) && !generated.has(p)
);
const currentSupport = trackedPaths.filter(p =>
  !p.startsWith("docs/") && !generated.has(p)
);
samePaths(currentDocs, documentPaths, "Complete docs/ inventory");
samePaths(currentSupport, supportPaths, "Complete non-doc support inventory");

assert(manifest.kaskad_snapshot.documentation_files === documentPaths.size,
  "Documentation count differs from snapshot");
assert(manifest.kaskad_snapshot.non_document_files === supportPaths.size,
  "Support artifact count differs from snapshot");

for (const result of manifest.formal_results) {
  assert(result.sources.length > 0, "No proof sources for " + result.id);
  for (const source of result.sources) {
    assert(trackedPaths.includes(source), "Missing proof source for " + result.id + ": " + source);
  }
}
for (const output of manifest.generated_outputs) {
  assert(trackedPaths.includes(output), "Missing generated output: " + output);
}

console.log("OK: " + documentPaths.size + " Kaskad documentation files, " +
  supportPaths.size + " support artifacts, " + bridgeIds.size +
  " typed bridges, " + familyIds.size + " Leibniz research families and " +
  manifest.formal_results.length + " formal-result records.");
console.log("All tracked snapshot files are accounted for. This validates inventory integrity, not mathematical truth.");
