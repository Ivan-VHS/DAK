import test from "node:test";
import assert from "node:assert/strict";

import { buildAtlasModel, SYSTEM_SPINE } from "../control-center/system-atlas.js";

function fixtures() {
  return {
    sourcePortfolio: {
      schema: "dak.source-portfolio.v4",
      version: 4,
      repositories: [
        {
          id: "reaper",
          repository: "Ivan-VHS/Reaper",
          path: "source-portfolio/Reaper",
          pinned_commit: "source-reaper-commit",
          domain: "language-and-toolchain",
          responsibility: "Language and compiler",
          runtime_boundary: "User-space only",
          build_system: "CMake / C17"
        },
        {
          id: "pytyliki",
          repository: "Ivan-VHS/Pytyliki",
          path: "source-portfolio/Pytyliki",
          pinned_commit: "same-pytyliki-commit",
          domain: "processor-systems",
          responsibility: "Compute and inspection",
          runtime_boundary: "Read-only host evidence",
          build_system: "CMake / C11"
        },
        {
          id: "kaskad",
          repository: "Ivan-VHS/Kaskad",
          path: "source-portfolio/Kaskad",
          pinned_commit: "kaskad-commit",
          domain: "mathematical-research",
          responsibility: "Research corpus",
          runtime_boundary: "User-space research tools",
          build_system: "CMake / C++"
        }
      ]
    },
    integrationGraph: {
      schema: "DAK.ecosystem-integration-graph.v1",
      version: 1,
      projects: [
        { id: "reaper", pinned_commit: "graph-reaper-commit" },
        { id: "pytyliki", pinned_commit: "same-pytyliki-commit" }
      ],
      interfaces: [
        {
          id: "pytyliki.reaper.c-abi.v1",
          producer: "pytyliki",
          consumer: "reaper",
          contract: "pytyliki.c-abi.v1",
          status: "implemented_interop",
          transport: "explicit-native-abi",
          artifacts: ["projects/pytyliki/src/interop.h"]
        }
      ]
    },
    moraWorkbenches: {
      schema: "dakos.mora-workbenches.v1",
      version: 1,
      workbenches: [
        { id: "reaper-workbench", name: "Reaper", project: "reaper", path: "projects/reaper" }
      ]
    },
    externalWorkbenches: {
      schema: "mora.external-workbenches.v1",
      version: 1,
      workbenches: [
        { id: "reaper", name: "Reaper Studio", project: "Ivan-VHS/Reaper" },
        { id: "kaskad", name: "Kaskad Research Atlas", project: "Ivan-VHS/Kaskad" },
        { id: "external-tool", name: "External Tool", project: "Ivan-VHS/External-Tool" }
      ]
    }
  };
}

test("System Atlas merges the four versioned registries without promoting missing edges", () => {
  const model = buildAtlasModel(fixtures());

  assert.equal(model.stats.projectCount, 3);
  assert.equal(model.stats.interfaceCount, 1);
  assert.equal(model.stats.pinDriftCount, 1);
  assert.equal(model.stats.alignedCount, 1);
  assert.equal(model.stats.unlinkedCount, 1);
  assert.equal(model.stats.moraWorkbenchCount, 1);
  assert.equal(model.stats.externalWorkbenchCount, 3);

  assert.equal(model.pinDrift[0].id, "reaper");
  assert.equal(model.aligned[0].id, "pytyliki");
  assert.equal(model.unlinked[0].id, "kaskad");
  assert.equal(model.projects.find((item) => item.id === "reaper").localWorkbench.name, "Reaper");
  assert.equal(model.projects.find((item) => item.id === "reaper").externalWorkbench.name, "Reaper Studio");
  assert.equal(model.interfaces[0].producerName, "Pytyliki");
  assert.equal(model.interfaces[0].consumerName, "Reaper");
  assert.equal(model.interfaces[0].maturityLabel, "INTEROP РЕАЛИЗОВАН");
  assert.equal(model.extraExternal[0].name, "External Tool");
});

test("System Atlas rejects unknown registry schemas instead of rendering guessed data", () => {
  const sources = fixtures();
  sources.integrationGraph.schema = "unknown.v99";
  assert.throws(() => buildAtlasModel(sources), /unsupported schema/);
});

test("System Atlas keeps the canonical six-layer execution spine", () => {
  assert.deepEqual(
    SYSTEM_SPINE.map((layer) => layer.id),
    ["boot", "kernel", "contracts", "services", "mora", "apps"]
  );
});
