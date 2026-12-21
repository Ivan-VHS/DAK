#!/usr/bin/env node
import { readFileSync } from "node:fs";
import { dirname, resolve } from "node:path";
import { fileURLToPath } from "node:url";

const ROOT = resolve(dirname(fileURLToPath(import.meta.url)), "..");
const GRAPH_PATH = "federation/reaper-os-dependency-graph.v1.json";
const GRAPH_SCHEMA_PATH = "schemas/reaper-os-dependency-graph.v1.schema.json";
const REPOSITORY_REGISTRY_PATH = "federation/repository-os.v1.json";
const REPOSITORY_IDS = [
  "repo.core.os",
  "repo.drivers.hw",
  "repo.snapshots.vault",
  "repo.ui.shells",
  "repo.community.ext"
];

function readJson(root, path) {
  return JSON.parse(readFileSync(resolve(root, path), "utf8"));
}

function hasDuplicates(values) {
  return new Set(values).size !== values.length;
}

function topologicalCount(packages) {
  const byId = new Map(packages.map(item => [item.id, item]));
  const indegree = new Map(packages.map(item => [item.id, 0]));
  const consumers = new Map(packages.map(item => [item.id, []]));
  for (const item of packages) {
    for (const dependency of item.depends_on) {
      if (!byId.has(dependency)) continue;
      indegree.set(item.id, indegree.get(item.id) + 1);
      consumers.get(dependency).push(item.id);
    }
  }
  const ready = [...indegree.entries()].filter(([, degree]) => degree === 0).map(([id]) => id);
  let visited = 0;
  for (let index = 0; index < ready.length; index += 1) {
    const id = ready[index];
    visited += 1;
    for (const consumer of consumers.get(id)) {
      const next = indegree.get(consumer) - 1;
      indegree.set(consumer, next);
      if (next === 0) ready.push(consumer);
    }
  }
  return visited;
}

export function validateDependencyGraphDocument(graph, repositoryRegistry) {
  const errors = [];
  const add = message => errors.push(message);

  if (graph?.schema !== "dak.reaper-os.dependency-graph.v1" || graph?.version !== 1 ||
      graph?.status !== "specified") {
    add("unsupported dependency graph schema/version/status");
  }

  const platforms = Array.isArray(graph?.platforms) ? graph.platforms : [];
  const platformIds = platforms.map(item => item?.id);
  if (platforms.length !== 2 || hasDuplicates(platformIds) ||
      !["desktop", "mobile"].every(id => platformIds.includes(id))) {
    add("platform graph must define Desktop and Mobile exactly once");
  }

  const repositories = Array.isArray(graph?.repositories) ? graph.repositories : [];
  const repositoryIds = repositories.map(item => item?.id);
  if (repositoryIds.length !== REPOSITORY_IDS.length || hasDuplicates(repositoryIds) ||
      REPOSITORY_IDS.some(id => !repositoryIds.includes(id))) {
    add("the five package repository sources must be present exactly once");
  }
  const priorities = repositories.map(item => item?.priority);
  const expectedRepositoryTypes = {
    "repo.core.os": ["core", 1],
    "repo.drivers.hw": ["drivers", 2],
    "repo.snapshots.vault": ["snapshots", 3],
    "repo.ui.shells": ["ui", 4],
    "repo.community.ext": ["extensions", 5]
  };
  if (hasDuplicates(priorities) || repositories.some(item => item?.status !== "specified")) {
    add("package repositories need unique priorities and specified-only maturity");
  }
  for (const item of repositories) {
    const expected = expectedRepositoryTypes[item?.id];
    if (!expected || item.kind !== expected[0] || item.priority !== expected[1]) {
      add("repository kind/priority mismatch: " + String(item?.id));
    }
  }
  for (const repository of repositories) {
    if (!Number.isInteger(repository.priority) || repository.priority < 1 ||
        !repository.offline_cache_dir?.startsWith("/") ||
        !["last_known_good", "fallback_hal", "snapshot_replica", "builtin", "sandbox_only"].includes(repository.cache_policy) ||
        !Array.isArray(repository.trust_requirements) || repository.trust_requirements.length === 0) {
      add("invalid repository descriptor: " + String(repository.id));
    }
  }

  const packageList = Array.isArray(graph?.packages) ? graph.packages : [];
  const packageIds = packageList.map(item => item?.id);
  if (packageIds.length === 0 || hasDuplicates(packageIds)) add("package IDs must be non-empty and unique");
  for (const item of packageList) {
    if (!repositoryIds.includes(item?.repository)) add("unknown repository for package " + String(item?.id));
    if (!["any", "desktop", "mobile"].includes(item?.target_role)) add("invalid target role for package " + String(item?.id));
    if (!["foundation", "sync", "ui", "extensions"].includes(item?.activation_stage)) add("invalid activation stage for package " + String(item?.id));
    if (!Array.isArray(item?.depends_on) || hasDuplicates(item.depends_on)) add("invalid dependency list for package " + String(item?.id));
    for (const dependency of item?.depends_on ?? []) {
      if (!packageIds.includes(dependency)) add("unknown package dependency " + dependency + " from " + String(item?.id));
      if (dependency === item?.id) add("self dependency is forbidden: " + String(item?.id));
    }
  }
  if (packageList.length && topologicalCount(packageList) !== packageList.length) {
    add("package dependency graph contains a cycle");
  }

  for (const role of ["desktop", "mobile"]) {
    if (!packageList.some(item => item.id === "ui." + role + ".shell" && item.target_role === role)) {
      add("missing platform shell package for " + role);
    }
    if (!packageList.some(item => item.id === "hardware.hal." + role && item.target_role === role)) {
      add("missing platform HAL package for " + role);
    }
  }
  const findPackage = id => packageList.find(item => item.id === id);
  const expectedEdges = {
    "storage.wal": ["crypto.blake3", "storage.snapshot_io"],
    "kernel.cryo": ["hardware.poll", "storage.wal"],
    "hardware.hal.desktop": ["hardware.poll", "kernel.cryo"],
    "hardware.hal.mobile": ["hardware.poll", "kernel.cryo"],
    "hardware.sensor": ["hardware.poll", "kernel.cryo"],
    "power.profile": ["hardware.poll", "kernel.cryo"],
    "transport.quic": ["hardware.poll", "kernel.cryo"],
    "bus.mesh.rmsp": ["kernel.cryo", "storage.wal", "transport.quic"],
    "vault.sync": ["bus.mesh.rmsp", "storage.wal"],
    "ui.desktop.shell": ["bus.mesh.rmsp", "vault.sync", "display.viewport_stream", "hardware.hal.desktop"],
    "ui.mobile.shell": ["bus.mesh.rmsp", "vault.sync", "display.viewport_stream", "hardware.hal.mobile"]
  };
  for (const [id, required] of Object.entries(expectedEdges)) {
    const item = findPackage(id);
    if (!item || required.some(dependency => !item.depends_on.includes(dependency))) {
      add("required dependency edges are missing for " + id);
    }
  }
  if (!findPackage("reaper.primitives") || findPackage("reaper.primitives").repository !== "repo.core.os") {
    add("core repository must provide Reaper language primitives");
  }
  const plugins = findPackage("ui.plugins");
  if (!plugins || !plugins.depends_on.includes("security.extension_sandbox")) {
    add("community extensions must depend on the extension sandbox");
  }

  const flows = Array.isArray(graph?.peer_flows) ? graph.peer_flows : [];
  const flowIds = flows.map(item => item?.id);
  if (!flows.length || hasDuplicates(flowIds)) add("peer flow IDs must be present and unique");
  for (const flow of flows) {
    if (!platformIds.includes(flow?.producer) || !platformIds.includes(flow?.consumer) ||
        flow.producer === flow.consumer || !Array.isArray(flow.data) || flow.data.length === 0 ||
        !Array.isArray(flow.constraints) || flow.constraints.length === 0) {
      add("invalid peer flow: " + String(flow?.id));
    }
  }
  if (!flows.some(item => item.producer === "desktop" && item.consumer === "mobile" && item.data.includes("SnapshotSealed"))) {
    add("Desktop-to-Mobile sealed snapshot flow is missing");
  }
  if (!flows.some(item => item.producer === "mobile" && item.consumer === "desktop" &&
      ["SET", "INC", "DEL"].every(op => item.data.includes(op)))) {
    add("Mobile-to-Desktop mutation flow is missing");
  }
  if (!flows.some(item => item.producer === "mobile" && item.consumer === "desktop" &&
      item.data.includes("indexing-request"))) {
    add("Mobile-to-Desktop resource offload flow is missing");
  }

  if (graph?.wal_contract?.magic_u32 !== "0x5257414C" ||
      graph?.wal_contract?.frame_checksum !== "BLAKE3") {
    add("WAL magic or frame checksum contract mismatch");
  }
  const walFields = graph?.wal_contract?.required_record_fields ?? [];
  if (!["local_lsn", "lamport_ts", "session_id", "key", "operation_kind"].every(field => walFields.includes(field))) {
    add("WAL record identity fields are incomplete");
  }
  const invariants = graph?.wal_contract?.invariants ?? [];
  if (!invariants.some(item => /before publishing.*in-memory index/i.test(item)) ||
      !invariants.some(item => /before emitting a network delta/i.test(item))) {
    add("WAL durability-before-publication/send invariants are missing");
  }

  if (graph?.offline_sync?.outbox !== "durable-local-wal" ||
      !graph?.offline_sync?.ack_identity?.includes("local_lsn") ||
      !graph?.offline_sync?.coalescing?.SET ||
      !graph?.offline_sync?.coalescing?.INC ||
      !graph?.offline_sync?.coalescing?.DEL) {
    add("offline replay and mutation-specific coalescing contract is incomplete");
  }
  if (graph?.conflict_resolution?.SET?.strategy !== "LWW" ||
      graph?.conflict_resolution?.INC?.strategy !== "PN-Counter" ||
      graph?.conflict_resolution?.DEL?.strategy !== "tombstone") {
    add("conflict resolution strategies must distinguish SET, INC and DEL");
  }
  if (graph?.mobile_power?.no_implicit_threshold !== true ||
      graph?.mobile_power?.required_link_status !== "online") {
    add("mobile offload must use an explicit battery threshold and an online peer");
  }
  if (JSON.stringify(graph?.activation_order) !== JSON.stringify(["foundation", "sync", "ui", "extensions"])) {
    add("activation order must be foundation -> sync -> ui -> extensions");
  }
  if (graph?.extension_policy?.sandbox_required !== true ||
      graph?.extension_policy?.may_block_core_boot !== false ||
      graph?.extension_policy?.auto_execute !== false) {
    add("extensions must remain sandboxed, non-blocking and non-auto-executed");
  }

  const plannedSources = new Set((repositoryRegistry?.planned_package_repositories ?? []).map(item => item?.id));
  for (const id of REPOSITORY_IDS) {
    if (!plannedSources.has(id)) add("planned Repository OS source missing: " + id);
  }
  if ((repositoryRegistry?.package_repositories ?? []).length !== 0) {
    add("specified package sources must not be promoted to active repositories");
  }
  return errors;
}

export function validateReaperOsDependencyGraph(root = ROOT) {
  let graph, schema, registry;
  try {
    graph = readJson(root, GRAPH_PATH);
    schema = readJson(root, GRAPH_SCHEMA_PATH);
    registry = readJson(root, REPOSITORY_REGISTRY_PATH);
  } catch (error) {
    return ["cannot load Reaper OS dependency graph inputs: " + error.message];
  }
  const errors = validateDependencyGraphDocument(graph, registry);
  if (schema.$id !== "urn:ivan-vhs:dak:reaper-os:dependency-graph:v1" ||
      schema.properties?.schema?.const !== "dak.reaper-os.dependency-graph.v1") {
    errors.push("dependency graph JSON Schema identity mismatch");
  }
  return errors;
}

if (process.argv[1] && resolve(process.argv[1]) === fileURLToPath(import.meta.url)) {
  const errors = validateReaperOsDependencyGraph();
  if (errors.length) {
    for (const error of errors) process.stderr.write("ERROR: " + error + "\n");
    process.exitCode = 1;
  } else {
    process.stdout.write("Reaper OS dependency graph v1: validated\n");
  }
}
