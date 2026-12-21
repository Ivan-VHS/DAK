#!/usr/bin/env node
import { readFileSync } from "node:fs";
import { resolve } from "node:path";
import { pathToFileURL } from "node:url";

export const PROJECTS = [
  "dak", "reaper", "pytyliki", "oplague",
  "ventusample", "kaskad", "ynifed", "memento"
];

const REPOSITORIES = {
  dak: "Ivan-VHS/DAK",
  reaper: "Ivan-VHS/Reaper",
  pytyliki: "Ivan-VHS/Pytyliki",
  oplague: "Ivan-VHS/OPlague",
  ventusample: "Ivan-VHS/VentuSample",
  kaskad: "Ivan-VHS/Kaskad",
  ynifed: "Ivan-VHS/Ynifed",
  memento: "Ivan-VHS/MEMENTO"
};

const BASELINE_STATUS = "specified_not_runtime_certified";

function isRecord(value) {
  return value !== null && typeof value === "object" && !Array.isArray(value);
}

function nonEmpty(value) {
  return typeof value === "string" && value.trim().length > 0;
}

function equalSet(actual, expected) {
  return actual.length === expected.length
    && new Set(actual).size === actual.length
    && expected.every(value => actual.includes(value));
}

export function validateMesh(mesh) {
  const errors = [];
  if (!isRecord(mesh)) return ["registry must be a JSON object"];

  if (mesh.schema !== "ivan-vhs.ecosystem-mesh.v1") errors.push("unsupported mesh schema");
  if (mesh.version !== 1) errors.push("mesh version must be 1");
  if (mesh.status !== "integration_baseline") errors.push("mesh status must remain integration_baseline");
  if (!nonEmpty(mesh.authority)) errors.push("registry authority is required");

  const policy = mesh.policy;
  if (!isRecord(policy)) {
    errors.push("policy must be an object");
  } else {
    const requiredTrue = ["repositories_remain_independent", "pin_exact_commits_before_reproducible_build"];
    const requiredFalse = [
      "floating_branch_consumption",
      "automatic_peer_code_execution",
      "kernel_loads_peer_code",
      "background_polling",
      "implicit_network_access",
      "hardware_or_driver_mutation"
    ];
    for (const key of requiredTrue) {
      if (policy[key] !== true) errors.push("policy." + key + " must be true");
    }
    for (const key of requiredFalse) {
      if (policy[key] !== false) errors.push("policy." + key + " must be false");
    }
    if (policy.source_of_truth !== "owning_repository") errors.push("source_of_truth must remain owning_repository");
    if (policy.audio_implementation_owner !== "VentuSample only") errors.push("audio implementation must remain owned by VentuSample");
    if (policy.mathematical_authority !== "Kaskad") errors.push("mathematical authority must remain Kaskad");
    if (!nonEmpty(policy.partial_failure)) errors.push("partial failure behavior must be explicit");
  }

  const projects = Array.isArray(mesh.projects) ? mesh.projects : [];
  if (!Array.isArray(mesh.projects)) errors.push("projects must be an array");
  const projectIds = projects.filter(isRecord).map(item => item.id);
  if (projects.length !== PROJECTS.length || !equalSet(projectIds, PROJECTS)) {
    errors.push("projects must contain each of the eight canonical repositories exactly once");
  }
  const projectById = new Map();
  for (const project of projects) {
    if (!isRecord(project)) {
      errors.push("project entries must be objects");
      continue;
    }
    const id = project.id;
    if (!PROJECTS.includes(id)) {
      errors.push("unknown project id: " + String(id));
      continue;
    }
    if (projectById.has(id)) errors.push("duplicate project id: " + id);
    projectById.set(id, project);
    if (project.repository !== REPOSITORIES[id]) errors.push(id + ": repository owner/name does not match canonical identity");
    if (!nonEmpty(project.role) || !nonEmpty(project.ownership) || !nonEmpty(project.integration_boundary)) {
      errors.push(id + ": role, ownership and integration boundary are required");
    }
    if (!Array.isArray(project.exports) || project.exports.length === 0) {
      errors.push(id + ": at least one exported capability is required");
    } else {
      const exportIds = [];
      for (const item of project.exports) {
        if (!isRecord(item) || !nonEmpty(item.id) || !nonEmpty(item.description) || !nonEmpty(item.reference)) {
          errors.push(id + ": each export needs id, description and owner reference");
        } else {
          exportIds.push(item.id);
        }
      }
      if (new Set(exportIds).size !== exportIds.length) errors.push(id + ": export IDs must be unique");
    }
    const expectedConsumers = PROJECTS.filter(peer => peer !== id);
    if (!Array.isArray(project.consumes) || !equalSet(project.consumes, expectedConsumers)) {
      errors.push(id + ": consumes must list every other repository exactly once");
    }
  }

  const links = Array.isArray(mesh.peer_links) ? mesh.peer_links : [];
  if (!Array.isArray(mesh.peer_links)) errors.push("peer_links must be an array");
  if (links.length !== 28) errors.push("peer_links must contain 28 directed links");
  const pairKeys = new Set();
  for (const link of links) {
    if (!isRecord(link)) {
      errors.push("peer link entries must be objects");
      continue;
    }
    const from = link.from;
    const to = link.to;
    if (!PROJECTS.includes(from) || !PROJECTS.includes(to)) {
      errors.push("peer link has an unknown endpoint");
      continue;
    }
    if (from === to) {
      errors.push("self-links are not allowed: " + from);
      continue;
    }
    const key = from + "->" + to;
    if (pairKeys.has(key)) errors.push("duplicate directed link: " + key);
    pairKeys.add(key);
    for (const field of ["from_to", "to_from", "channel", "guardrail"]) {
      if (!nonEmpty(link[field])) errors.push(key + ": " + field + " must not be empty");
    }
    if (link.status !== BASELINE_STATUS) {
      errors.push(key + ": runtime status cannot be promoted without a new evidence-bearing contract revision");
    }
  }
  for (const from of PROJECTS) {
    for (const to of PROJECTS) {
      if (from !== to && !pairKeys.has(from + "->" + to)) {
        errors.push("missing directed link: " + from + "->" + to);
      }
    }
  }

  const contracts = Array.isArray(mesh.shared_contracts) ? mesh.shared_contracts : [];
  if (!Array.isArray(mesh.shared_contracts) || contracts.length === 0) {
    errors.push("shared_contracts must be a non-empty array");
  }
  const contractIds = [];
  for (const contract of contracts) {
    if (!isRecord(contract) || !nonEmpty(contract.id) || !PROJECTS.includes(contract.owner)
      || !nonEmpty(contract.authority) || !nonEmpty(contract.purpose) || !nonEmpty(contract.reference)) {
      errors.push("each shared contract needs a known owner, unique id, authority, purpose and reference");
    } else {
      contractIds.push(contract.id);
    }
  }
  if (new Set(contractIds).size !== contractIds.length) errors.push("shared contract IDs must be unique");

  const flows = Array.isArray(mesh.end_to_end_flows) ? mesh.end_to_end_flows : [];
  if (!Array.isArray(mesh.end_to_end_flows) || flows.length < 4) errors.push("at least four end-to-end flows are required");
  const flowIds = [];
  for (const flow of flows) {
    if (!isRecord(flow) || !nonEmpty(flow.id) || !nonEmpty(flow.result)
      || !Array.isArray(flow.steps) || flow.steps.length < 2 || flow.steps.some(step => !nonEmpty(step))) {
      errors.push("each end-to-end flow needs an id, at least two non-empty steps and a result");
    } else {
      flowIds.push(flow.id);
    }
  }
  if (new Set(flowIds).size !== flowIds.length) errors.push("end-to-end flow IDs must be unique");
  if (!Array.isArray(mesh.implementation_gates) || mesh.implementation_gates.length < 4
    || mesh.implementation_gates.some(gate => !nonEmpty(gate))) {
    errors.push("implementation gates must be explicit and non-empty");
  }
  if (!Array.isArray(mesh.non_goals) || mesh.non_goals.length === 0
    || mesh.non_goals.some(item => !nonEmpty(item))) {
    errors.push("non-goals must be explicit and non-empty");
  }
  return errors;
}

function main() {
  const registryPath = resolve(process.cwd(), "federation/ivan-vhs-ecosystem-mesh.v1.json");
  let mesh;
  try {
    mesh = JSON.parse(readFileSync(registryPath, "utf8"));
  } catch (error) {
    console.error("Cannot load ecosystem mesh registry:", error.message);
    return 2;
  }
  const errors = validateMesh(mesh);
  if (errors.length > 0) {
    for (const error of errors) console.error("ERROR:", error);
    return 1;
  }
  console.log("Ivan-VHS mesh contract valid: 8 repositories, 28 directed links, "
    + mesh.shared_contracts.length + " shared contracts, "
    + mesh.end_to_end_flows.length + " end-to-end flows.");
  console.log("Runtime status remains explicitly uncertified until pair-level tests pass.");
  return 0;
}

if (process.argv[1] && import.meta.url === pathToFileURL(resolve(process.argv[1])).href) {
  process.exitCode = main();
}
