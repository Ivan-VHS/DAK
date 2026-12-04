import test from "node:test";
import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import { resolve } from "node:path";
import { validateDependencyGraphDocument, validateReaperOsDependencyGraph } from "../tools/validate_reaper_os_dependency_graph.mjs";

const graph = JSON.parse(readFileSync(resolve("federation/reaper-os-dependency-graph.v1.json"), "utf8"));
const repositories = JSON.parse(readFileSync(resolve("federation/repository-os.v1.json"), "utf8"));

test("Reaper OS dependency graph and planned package sources are consistent", () => {
  assert.deepEqual(validateReaperOsDependencyGraph(), []);
});

test("dependency graph rejects a package cycle", () => {
  const cyclic = structuredClone(graph);
  cyclic.packages.find(item => item.id === "kernel.cryo").depends_on.push("ui.desktop.shell");
  assert.ok(validateDependencyGraphDocument(cyclic, repositories).some(message => message.includes("cycle")));
});

test("dependency graph rejects an unknown package reference", () => {
  const invalid = structuredClone(graph);
  invalid.packages.find(item => item.id === "storage.wal").depends_on.push("storage.not-real");
  assert.ok(validateDependencyGraphDocument(invalid, repositories).some(message => message.includes("unknown package dependency")));
});

test("dependency graph does not promote planned sources to active repositories", () => {
  const invalid = structuredClone(repositories);
  invalid.package_repositories.push({ id: "repo.core.os", format: "custom", status: "specified" });
  assert.ok(validateDependencyGraphDocument(graph, invalid).some(message => message.includes("must not be promoted")));
});
