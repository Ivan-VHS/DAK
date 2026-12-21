import { readFile, writeFile } from "node:fs/promises";
import { dirname, resolve } from "node:path";
import { fileURLToPath } from "node:url";

const root = resolve(dirname(fileURLToPath(import.meta.url)), "../..");
const path = value => resolve(root, value);
const readJson = async value => JSON.parse(await readFile(path(value), "utf8"));
const [mora, adapters, existingText] = await Promise.all([
  readJson("mora/apps.json"),
  readJson("mobile-dak/contracts/repository-adapters.v1.json"),
  readFile(path("mobile-dak/catalog/mobile-app-catalog.v1.json"), "utf8")
]);
const existing = JSON.parse(existingText);
const oldApps = new Map(existing.builtInApps.map(app => [app.id, app]));
const audioRestrictedIds = new Set(["cockos", "olaab"]);

const rebuiltApps = mora.built_in_apps.map(app => {
  const previous = oldApps.get(app.id) ?? {};
  const restricted = audioRestrictedIds.has(app.id);
  return {
    ...previous,
    id: app.id,
    name: app.name,
    category: app.category,
    domain: app.domain ?? previous.domain ?? null,
    maturity: app.maturity ?? previous.maturity ?? "catalogued",
    summary: previous.summary ?? (app.name + " is a DAK first-party application surface in the canonical Mora catalogue."),
    source: {
      repository: "Ivan-VHS/DAK",
      path: "mora/apps.json",
      url: "https://github.com/Ivan-VHS/DAK/blob/main/mora/apps.json"
    },
    mobileStatus: restricted ? "policy-limited" : (previous.mobileStatus ?? "catalog-surface"),
    mobileStatusLabel: restricted
      ? "CATALOGUE · VENTUSAMPLE OWNS AUDIO"
      : (previous.mobileStatusLabel ?? "MORA APP · MOBILE SURFACE"),
    limitations: previous.limitations ?? [
      "Catalogue entry makes this application discoverable; it does not imply a complete native mobile implementation.",
      "Sensor, network, file, process and privileged behavior requires a separately tested native capability."
    ]
  };
});

const catalog = { ...existing, builtInApps: rebuiltApps };
const serialized = JSON.stringify(catalog, null, 2) + "\n";
const adapterIds = new Set(adapters.adapters.map(adapter => adapter.id));
const expectedIds = new Set(mora.built_in_apps.map(app => app.id));
const actualIds = new Set(rebuiltApps.map(app => app.id));
const missingApps = [...expectedIds].filter(id => !actualIds.has(id));
const missingAdapters = catalog.repositoryWorkbenches
  .flatMap(workbench => workbench.adapterIds)
  .filter(id => !adapterIds.has(id));
const duplicatedApps = rebuiltApps
  .map(app => app.id)
  .filter((id, index, all) => all.indexOf(id) !== index);

if (catalog.contract !== "dak-anthem.mobile-catalog.v1") throw new Error("Unsupported mobile catalogue contract");
if (missingApps.length || missingAdapters.length || duplicatedApps.length) {
  throw new Error(JSON.stringify({ missingApps, missingAdapters, duplicatedApps }));
}
if (catalog.repositoryWorkbenches.length !== 9) throw new Error("The nine peer repositories must be represented");
if (!catalog.internalProjects.some(project => project.id === "internal-potreby")) throw new Error("Potreby project surface is missing");
if (!catalog.internalProjects.some(project => project.id === "internal-entropy-relay")) throw new Error("Entropy Relay project surface is missing");
if (!catalog.repositoryWorkbenches.some(project => project.id === "repo-ventusample" && project.mobileStatus === "native-limited")) {
  throw new Error("VentuSample native audio ownership is missing");
}
for (const id of audioRestrictedIds) {
  const app = rebuiltApps.find(item => item.id === id);
  if (!app || app.mobileStatus !== "policy-limited") throw new Error(id + " must remain discovery-only for audio/DSP");
}

const catalogPath = path("mobile-dak/catalog/mobile-app-catalog.v1.json");
const androidPath = path("mobile-dak/android/app/src/main/assets/mobile-app-catalog.v1.json");
if (process.argv.includes("--write")) {
  await writeFile(catalogPath, serialized, "utf8");
  await writeFile(androidPath, serialized, "utf8");
} else {
  if (serialized !== existingText) throw new Error("Mora registry changed; run npm run catalog:sync");
  const androidText = await readFile(androidPath, "utf8");
  if (androidText !== serialized) throw new Error("Android asset catalogue is stale; run npm run catalog:sync");
}
console.log("DAK ANTHEM catalogue verified: " + rebuiltApps.length + " Mora apps, " +
  catalog.repositoryWorkbenches.length + " peer repositories, " + catalog.internalProjects.length +
  " internal games, " + adapters.adapters.length + " adapter contracts.");
