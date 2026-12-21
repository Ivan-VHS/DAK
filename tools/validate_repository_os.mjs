#!/usr/bin/env node
import { existsSync, readFileSync, realpathSync, statSync } from "node:fs";
import { dirname, isAbsolute, relative, resolve, sep } from "node:path";
import { fileURLToPath } from "node:url";

const ROOT = resolve(dirname(fileURLToPath(import.meta.url)), "..");
const EXPECTED = new Set(["dak", "pytyliki", "reaper", "oplague", "ventusample"]);
const ADAPTERS = {
  dak: ["docs/REPOSITORY_OS_V1.md", "schemas/repository-os.v1.schema.json"],
  pytyliki: ["projects/pytyliki/docs/REPOSITORY_OS_ADAPTER_V1.md", "projects/pytyliki/schemas/pytyliki.repository-os-evidence.v1.schema.json"],
  reaper: ["projects/reaper/docs/REPOSITORY_OS_SEMANTICS_V1.md", "projects/reaper/schemas/reaper.repository-plan.v1.schema.json"],
  oplague: ["projects/oplague/docs/REPOSITORY_OS_ADAPTER_V1.md", "projects/oplague/schemas/oplage.repository-os-evidence.v1.schema.json"],
  ventusample: ["projects/ventusample/docs/REPOSITORY_OS_ADAPTER_V1.md", "projects/ventusample/schemas/ventusample.repository-os-artifact.v1.schema.json"]
};

function readJson(root, path) {
  return JSON.parse(readFileSync(resolve(root, path), "utf8"));
}

function safeFile(root, path) {
  if (typeof path !== "string" || !path || isAbsolute(path) ||
      path.includes(String.fromCharCode(92)) ||
      path.split("/").some(part => part === ".." || part === "")) {
    throw new Error("unsafe repository OS path: " + String(path));
  }
  const absolute = resolve(root, path);
  const rel = relative(root, absolute);
  if (rel === ".." || rel.startsWith(".." + sep)) {
    throw new Error("repository OS path escapes root: " + path);
  }
  if (!statSync(absolute).isFile()) {
    throw new Error("repository OS artifact is not a regular file: " + path);
  }
  const realRel = relative(root, realpathSync(absolute));
  if (realRel === ".." || realRel.startsWith(".." + sep)) {
    throw new Error("repository OS artifact resolves outside root: " + path);
  }
}

function resolvePointer(document, pointer) {
  if (pointer === "#") return document;
  if (!pointer.startsWith("#/")) throw new Error("unsupported local JSON Schema reference: " + pointer);
  return pointer.slice(2).split("/").map(x => x.replace(/~1/g, "/").replace(/~0/g, "~"))
    .reduce((value, key) => value?.[key], document);
}

function checkLocalRefs(document, label, errors) {
  const visit = (value, path = "$") => {
    if (!value || typeof value !== "object") return;
    if (typeof value.$ref === "string" && value.$ref.startsWith("#/")) {
      if (resolvePointer(document, value.$ref) === undefined) {
        errors.push(label + ": unresolved local reference " + value.$ref + " at " + path);
      }
    }
    for (const [key, child] of Object.entries(value)) visit(child, path + "." + key);
  };
  visit(document);
}

export function validateRepositoryOs(root = ROOT) {
  const errors = [];
  const add = message => errors.push(message);
  let registry, ontologySchema, registrySchema;
  try {
    registry = readJson(root, "federation/repository-os.v1.json");
    ontologySchema = readJson(root, "schemas/repository-os.v1.schema.json");
    registrySchema = readJson(root, "schemas/repository-os-federation.v1.schema.json");
  } catch (error) {
    return ["cannot load Repository OS registry/schema: " + error.message];
  }

  if (registry.schema !== "ivan-vhs.repository-os.federation.v1" || registry.version !== 1) {
    add("unsupported Repository OS federation schema/version");
  }
  if (registry.contract?.id !== "ivan-vhs.repository-os.v1" ||
      registry.contract?.status !== "specified") add("canonical contract identity/status mismatch");
  if (registry.canonicalization?.json !== "RFC 8785 JCS" ||
      registry.canonicalization?.digest !== "SHA-256") add("canonicalization contract mismatch");

  const peers = registry.engineering_repositories;
  const peerIds = new Set((Array.isArray(peers) ? peers : []).map(peer => peer?.id));
  if (peerIds.size !== EXPECTED.size || [...EXPECTED].some(id => !peerIds.has(id))) {
    add("engineering repository set must be exactly DAK, Pytyliki, Reaper, OPlague and VentuSample");
  }
  if (peerIds.has("kaskad")) add("Kaskad must remain outside the software lifecycle federation");

  for (const peer of Array.isArray(peers) ? peers : []) {
    if (peer.status !== "specified") add(peer.id + ": documentation-only adapter must remain specified");
    const paths = ADAPTERS[peer.id];
    if (!paths) {
      add("unexpected engineering repository: " + peer.id);
      continue;
    }
    if (peer.adapter_document !== paths[0] || peer.adapter_schema !== paths[1]) {
      add(peer.id + ": adapter document/schema paths differ from the canonical map");
    }
    if (peer.adapter_document !== undefined && peer.adapter_schema !== undefined) {
      try {
        const documentExists = existsSync(resolve(root, peer.adapter_document));
        const schemaExists = existsSync(resolve(root, peer.adapter_schema));
        if (documentExists !== schemaExists) {
          add(peer.id + ": pinned adapter checkout contains only part of its document/schema pair");
        } else if (documentExists) {
          safeFile(root, peer.adapter_document);
          safeFile(root, peer.adapter_schema);
          const adapterSchema = readJson(root, peer.adapter_schema);
          if (typeof adapterSchema.$schema !== "string" || typeof adapterSchema.$id !== "string") {
            add(peer.id + ": adapter schema must declare a dialect and stable schema ID");
          }
          checkLocalRefs(adapterSchema, peer.id + " adapter schema", errors);
        }
      } catch (error) {
        add(peer.id + ": " + error.message);
      }
    }
  }

  if (!Array.isArray(registry.package_repositories) || registry.package_repositories.length !== 0) {
    add("no active package repository may be claimed at this stage");
  }
  const apt = registry.planned_package_repositories?.find(item => item.id === "dak.apt.system");
  if (!apt || apt.format !== "apt" || apt.driver !== "repository-os.apt.v1" || apt.status !== "specified") {
    add("APT reference driver must remain specified, not implemented");
  }
  const channelIds = new Set((registry.channels ?? []).map(channel => channel.id));
  if (["stable", "beta", "nightly"].some(id => !channelIds.has(id))) {
    add("stable, beta and nightly channel policies must all be declared");
  }
  if (!registry.trust_invariants?.some(text => /Acquire-By-Hash.*not downgrade protection/i.test(text))) {
    add("Acquire-By-Hash must not be described as downgrade protection");
  }
  if (!registry.trust_invariants?.some(text => /parent_snapshot.*does not confer trust/i.test(text))) {
    add("snapshot parent lineage must not confer inherited trust");
  }

  if (ontologySchema.$id !== "urn:ivan-vhs:repository-os:record:v1") add("ontology schema ID mismatch");
  const records = ontologySchema.allOf?.[1]?.oneOf;
  const kinds = new Set((records ?? []).map(record => record.properties?.kind?.const));
  if (kinds.size !== 14) add("ontology schema must define twelve distinct record kinds");
  checkLocalRefs(ontologySchema, "ontology schema", errors);
  checkLocalRefs(registrySchema, "federation schema", errors);

  const files = [
    "docs/REPOSITORY_OS_V1.md",
    "docs/REPOSITORY_FEDERATION.md",
    "docs/README.md",
    "schemas/repository-os.v1.schema.json",
    "schemas/repository-os-federation.v1.schema.json",
    "federation/repository-os.v1.json"
  ];
  for (const path of files) {
    try { safeFile(root, path); }
    catch (error) { add(error.message); }
  }
  return errors;
}

if (process.argv[1] && resolve(process.argv[1]) === fileURLToPath(import.meta.url)) {
  const errors = validateRepositoryOs();
  if (errors.length) {
    for (const error of errors) process.stderr.write("ERROR: " + error + "\n");
    process.exitCode = 1;
  } else {
    process.stdout.write("Repository OS v1 registry and schema references: validated\n");
  }
}
