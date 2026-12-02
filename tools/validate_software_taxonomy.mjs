import { readFileSync } from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";

const ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), "..");
const REGISTRY_PATH = ".architecture/software-taxonomy.v1.json";
const SCHEMA_PATH = "schemas/software-taxonomy.v1.schema.json";
const REAPER_POLICY_PATH = "duckos/system/software_taxonomy.rpr";
const LAYER_IDS = [
    "boot-hardware-virtualization",
    "kernel-and-system-services",
    "toolchain-and-verification",
    "shell-graphics-data-and-network",
    "user-applications-and-games"
];
const EXPECTED_LAYER_COUNTS = [4, 6, 8, 7, 7];
const MATURITY = new Set([
    "implemented", "partial", "specified", "external",
    "planned", "prototype", "out-of-scope", "target-scenario"
]);
const DOMAINS = new Set([
    "boot", "external", "future-system", "reference-policy", "kernel",
    "host-tooling", "application", "ecosystem", "host-application", "scenario"
]);
const OWNERS = new Set([
    "boot", "external", "kernel", "reaper-policy", "verification",
    "host-build", "host-ui", "ecosystem", "product-scope"
]);

function isRecord(value) {
    return value !== null && typeof value === "object" && !Array.isArray(value);
}

function isRepositoryRelativePath(value) {
    return typeof value === "string" && value.length > 0 &&
        !value.startsWith("/") && !value.includes(String.fromCharCode(92)) &&
        !value.split("/").some(part => part === "" || part === "." || part === "..");
}

export function extractReaperTaxonomy(source) {
    const opening = 'export craft taxonomy_catalogue() {\\n    yield [\\n';
    const closing = '\\n    ]\\n}';
    if (typeof source !== "string") return null;

    const openingIndex = source.indexOf(opening);
    if (openingIndex < 0) return null;
    const catalogueStart = openingIndex + opening.length;
    const catalogueEnd = source.indexOf(closing, catalogueStart);
    if (catalogueEnd < 0) return null;

    const catalogueBody = source.slice(catalogueStart, catalogueEnd);
    const candidateLines = catalogueBody.split("\\n").map(line => line.trim()).filter(Boolean);
    const matches = [...catalogueBody.matchAll(/^\\s*\\["([^"]+)", "([^"]+)", "([^"]+)"\\],?$/gm)];
    if (candidateLines.length !== matches.length) return null;

    return matches.map((match) => ({
        id: match[1],
        layer_id: match[2],
        maturity: match[3]
    }));
}

function validateSchemaEnvelope(schema, registry) {
    const errors = [];
    if (!isRecord(schema) || schema.type !== "object" ||
        !isRecord(schema.properties) || !Array.isArray(schema.required)) {
        return ["software taxonomy schema has an invalid top-level object contract"];
    }
    if (schema.properties.schema?.const !== registry.schema ||
        schema.properties.version?.const !== registry.version ||
        schema.properties.repository?.const !== registry.repository) {
        errors.push("taxonomy schema identity does not match its registry");
    }
    if (schema.properties.layers?.minItems !== 5 ||
        schema.properties.layers?.maxItems !== 5 ||
        schema.properties.software_types?.minItems !== 32 ||
        schema.properties.software_types?.maxItems !== 32) {
        errors.push("taxonomy schema must require exactly five layers and 32 software types");
    }
    if (schema.properties.software_types?.items?.additionalProperties !== false) {
        errors.push("software type schema must define closed descriptor objects");
    }
    return errors;
}

export function validateSoftwareTaxonomy(registry, options = {}) {
    const errors = [];
    const schema = options.schema;
    if (!isRecord(registry)) return ["software taxonomy registry must be an object"];
    if (registry.schema !== "dak.software-taxonomy.v1" ||
        registry.version !== 1 || registry.repository !== "Ivan-VHS/DAK") {
        errors.push("unsupported software taxonomy identity or version");
    }
    if (registry.schema_ref !== "../schemas/software-taxonomy.v1.schema.json" ||
        registry.$schema !== "https://json-schema.org/draft/2020-12/schema") {
        errors.push("taxonomy registry must reference its canonical schema and JSON Schema dialect");
    }
    if (typeof registry.reviewed_at !== "string" ||
        !new RegExp("^[0-9]{4}-[0-9]{2}-[0-9]{2}$").test(registry.reviewed_at)) {
        errors.push("reviewed_at must be an ISO date");
    }
    for (const key of ["classification_rule", "evidence_rule"]) {
        if (typeof registry[key] !== "string" || registry[key].trim().length === 0) {
            errors.push(`${key} must be a non-empty policy statement`);
        }
    }
    if (!Array.isArray(registry.layers) || !Array.isArray(registry.software_types)) {
        return [...errors, "layers and software_types must be arrays"];
    }
    if (schema !== undefined) errors.push(...validateSchemaEnvelope(schema, registry));
    if (typeof options.reaperSource !== "string") {
        errors.push("Reaper taxonomy source is required for cross-language parity validation");
    } else {
        const reaperTypes = extractReaperTaxonomy(options.reaperSource);
        if (!Array.isArray(reaperTypes)) {
            errors.push("Reaper taxonomy catalogue is missing or malformed");
        } else {
            const registryTypes = registry.software_types.map(({ id, layer_id, maturity }) => ({
                id, layer_id, maturity
            }));
            if (JSON.stringify(reaperTypes) !== JSON.stringify(registryTypes)) {
                errors.push("Reaper catalogue must match the JSON registry in category identity, order, layer and maturity");
            }
        }
    }

    if (registry.layers.length !== 5) errors.push("taxonomy must define exactly five architectural layers");
    const layerIds = new Set();
    for (const [index, layer] of registry.layers.entries()) {
        const label = `layers[${index}]`;
        if (!isRecord(layer)) {
            errors.push(`${label} must be an object`);
            continue;
        }
        if (layer.ordinal !== index + 1) errors.push(`${label}.ordinal must preserve layer order`);
        if (layer.id !== LAYER_IDS[index]) errors.push(`${label}.id is not the canonical layer at this position`);
        if (typeof layer.id !== "string" || layerIds.has(layer.id)) {
            errors.push(`${label}.id must be unique`);
        } else {
            layerIds.add(layer.id);
        }
        for (const field of ["name_en", "name_ru", "purpose", "boundary"]) {
            if (typeof layer[field] !== "string" || layer[field].trim().length === 0) {
                errors.push(`${label}.${field} must be non-empty`);
            }
        }
    }

    if (registry.software_types.length !== 32) errors.push("taxonomy must define exactly 32 software types");
    const ids = new Set();
    const ordinals = new Set();
    const layerCounts = new Map(LAYER_IDS.map(id => [id, 0]));
    for (const [index, item] of registry.software_types.entries()) {
        const label = `software_types[${index}]`;
        if (!isRecord(item)) {
            errors.push(`${label} must be an object`);
            continue;
        }
        if (!Number.isInteger(item.ordinal) || item.ordinal !== index + 1 ||
            item.ordinal < 1 || item.ordinal > 32) {
            errors.push(`${label}.ordinal must be stable sequence number ${index + 1}`);
        }
        if (ordinals.has(item.ordinal)) errors.push(`${label} duplicates ordinal ${item.ordinal}`);
        ordinals.add(item.ordinal);
        if (typeof item.id !== "string" || !/^[a-z0-9][a-z0-9-]*$/.test(item.id)) {
            errors.push(`${label}.id is not a stable lowercase identifier`);
        } else if (ids.has(item.id)) {
            errors.push(`${label} duplicates id ${item.id}`);
        } else {
            ids.add(item.id);
        }
        for (const field of ["name_ru", "name_en", "summary", "implementation_boundary", "next_gate"]) {
            if (typeof item[field] !== "string" || item[field].trim().length === 0) {
                errors.push(`${label}.${field} must be non-empty`);
            }
        }
        if (!layerIds.has(item.layer_id)) {
            errors.push(`${label}.layer_id does not reference a declared layer`);
        } else {
            layerCounts.set(item.layer_id, layerCounts.get(item.layer_id) + 1);
        }
        if (!MATURITY.has(item.maturity)) errors.push(`${label}.maturity is not recognized`);
        if (!DOMAINS.has(item.execution_domain)) errors.push(`${label}.execution_domain is not recognized`);
        if (!OWNERS.has(item.owner)) errors.push(`${label}.owner is not recognized`);
        if (!Array.isArray(item.evidence_paths) || item.evidence_paths.length === 0 ||
            item.evidence_paths.some(source => !isRepositoryRelativePath(source))) {
            errors.push(`${label}.evidence_paths must contain normalized repository-relative paths`);
        }
    }

    for (const [index, layerId] of LAYER_IDS.entries()) {
        if (layerCounts.get(layerId) !== EXPECTED_LAYER_COUNTS[index]) {
            errors.push(`${layerId} must contain exactly ${EXPECTED_LAYER_COUNTS[index]} categories`);
        }
    }
    return errors;
}

export function loadSoftwareTaxonomy(root = ROOT) {
    const registry = JSON.parse(readFileSync(path.join(root, REGISTRY_PATH), "utf8"));
    const schema = JSON.parse(readFileSync(path.join(root, SCHEMA_PATH), "utf8"));
    const reaperSource = readFileSync(path.join(root, REAPER_POLICY_PATH), "utf8");
    return { registry, schema, reaperSource };
}

function main() {
    let loaded;
    try {
        loaded = loadSoftwareTaxonomy(ROOT);
    } catch (error) {
        process.stderr.write(`software taxonomy: could not load registry/schema: ${error.message}\n`);
        process.exitCode = 1;
        return;
    }
    const errors = validateSoftwareTaxonomy(loaded.registry, { schema: loaded.schema, reaperSource: loaded.reaperSource });
    if (errors.length > 0) {
        for (const error of errors) process.stderr.write(`ERROR: ${error}\n`);
        process.exitCode = 1;
        return;
    }
    process.stdout.write(
        `Validated ${loaded.registry.software_types.length} software types across ${loaded.registry.layers.length} layers (4/6/8/7/7).\n`
    );
}

if (process.argv[1] && path.resolve(process.argv[1]) === fileURLToPath(import.meta.url)) {
    main();
}
