import { readFileSync, realpathSync, statSync } from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";

const ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), "..");
const REGISTRY_PATH = ".architecture/repository-layout.v1.json";
const SCHEMA_PATH = "schemas/repository-layout.v1.schema.json";

function isRecord(value) {
    return value !== null && typeof value === "object" && !Array.isArray(value);
}

function isInsideRoot(root, candidate) {
    const relative = path.relative(root, candidate);
    return relative === "" || (!relative.startsWith("..") && !path.isAbsolute(relative));
}

function validateSchemaEnvelope(schema, layout) {
    const errors = [];
    if (!isRecord(schema) || schema.type !== "object" ||
        !isRecord(schema.properties) || !Array.isArray(schema.required)) {
        return ["repository layout schema has an invalid top-level object contract"];
    }

    if (!schema.required.includes("entries") ||
        !schema.required.includes("planned_subsystems") ||
        !schema.required.includes("known_gaps")) {
        errors.push("repository layout schema omits a required registry section");
    }
    if (schema.properties.schema?.const !== layout.schema ||
        schema.properties.version?.const !== layout.version ||
        schema.properties.repository?.const !== layout.repository) {
        errors.push("repository layout schema identity does not match the registry");
    }
    if (schema.properties.entries?.type !== "array" ||
        schema.properties.entries?.items?.additionalProperties !== false) {
        errors.push("repository layout schema must define closed entry objects");
    }
    if (schema.properties.planned_subsystems?.items?.properties?.status?.const !== "planned") {
        errors.push("planned subsystem schema must require the planned status");
    }
    return errors;
}

export function validateRepositoryLayout(layout, options = {}) {
    const root = path.resolve(options.root ?? ROOT);
    const schema = options.schema;
    const errors = [];

    if (!isRecord(layout)) return ["repository layout registry must be a JSON object"];
    if (layout.schema !== "duckos.repository-layout.v1") {
        errors.push("unsupported repository layout schema identifier");
    }
    if (layout.version !== 1) errors.push("repository layout version must be 1");
    if (layout.repository !== "Ivan-VHS/DAK") {
        errors.push("repository identity must be Ivan-VHS/DAK");
    }
    if (layout.schema_ref !== "../schemas/repository-layout.v1.schema.json") {
        errors.push("schema_ref must identify the canonical repository-layout schema");
    }
    if (typeof layout.profile_version !== "string" ||
        !/^[0-9]+\.[0-9]+\.[0-9]+$/.test(layout.profile_version)) {
        errors.push("profile_version must use semantic version syntax");
    }
    if (!Array.isArray(layout.entries) || !Array.isArray(layout.planned_subsystems) ||
        !Array.isArray(layout.known_gaps)) {
        errors.push("entries, planned_subsystems and known_gaps must be arrays");
        return errors;
    }

    if (schema !== undefined) errors.push(...validateSchemaEnvelope(schema, layout));

    const ids = new Set();
    const paths = new Set();

    for (const [index, entry] of layout.entries.entries()) {
        const label = `entries[${index}]`;
        if (!isRecord(entry)) {
            errors.push(`${label} must be an object`);
            continue;
        }

        const requiredFields = ["id", "path", "kind", "layer", "owner", "state", "required", "purpose"];
        for (const field of requiredFields) {
            if (!(field in entry)) errors.push(`${label} is missing ${field}`);
        }
        if (typeof entry.id !== "string" || !/^[a-z0-9][a-z0-9._-]*$/.test(entry.id)) {
            errors.push(`${label}.id is not a stable lowercase identifier`);
        } else if (ids.has(entry.id)) {
            errors.push(`${label} duplicates id ${entry.id}`);
        } else {
            ids.add(entry.id);
        }

        if (typeof entry.path !== "string" || entry.path.length === 0 ||
            entry.path.startsWith("/") || entry.path.includes("\\") ||
            entry.path.split("/").some(part => part === "" || part === "." || part === "..")) {
            errors.push(`${label}.path must be a normalized repository-relative path`);
            continue;
        }
        if (paths.has(entry.path)) errors.push(`${label} duplicates path ${entry.path}`);
        paths.add(entry.path);

        if (!["file", "directory"].includes(entry.kind)) {
            errors.push(`${label}.kind must be file or directory`);
            continue;
        }
        if (!["present", "partial"].includes(entry.state)) {
            errors.push(`${label}.state must be present or partial; planned paths belong in planned_subsystems`);
        }
        if (typeof entry.required !== "boolean" || typeof entry.layer !== "string" ||
            typeof entry.owner !== "string" || typeof entry.purpose !== "string" ||
            entry.layer.length === 0 || entry.owner.length === 0 || entry.purpose.length === 0) {
            errors.push(`${label} contains invalid ownership, layer, purpose or required metadata`);
        }

        const absolutePath = path.resolve(root, entry.path);
        if (!isInsideRoot(root, absolutePath)) {
            errors.push(`${label}.path escapes the repository root`);
            continue;
        }

        let info;
        try {
            info = statSync(absolutePath);
        } catch {
            if (entry.required === true) errors.push(`required path is missing: ${entry.path}`);
            continue;
        }

        try {
            const realPath = realpathSync(absolutePath);
            if (!isInsideRoot(root, realPath)) {
                errors.push(`path resolves outside the repository root: ${entry.path}`);
                continue;
            }
        } catch {
            errors.push(`path cannot be resolved safely: ${entry.path}`);
            continue;
        }

        if (entry.kind === "file" && !info.isFile()) {
            errors.push(`expected a file: ${entry.path}`);
        }
        if (entry.kind === "directory" && !info.isDirectory()) {
            errors.push(`expected a directory: ${entry.path}`);
        }
    }

    for (const [index, item] of layout.planned_subsystems.entries()) {
        const label = `planned_subsystems[${index}]`;
        if (!isRecord(item) || typeof item.id !== "string" ||
            typeof item.layer !== "string" || item.status !== "planned" ||
            !Array.isArray(item.blocked_by) || item.blocked_by.length === 0 ||
            typeof item.acceptance !== "string" || item.acceptance.length === 0) {
            errors.push(`${label} must declare an id, layer, planned status, blockers and acceptance evidence`);
            continue;
        }
        if (ids.has(item.id)) errors.push(`${label} duplicates id ${item.id}`);
        ids.add(item.id);
    }

    for (const [index, gap] of layout.known_gaps.entries()) {
        const label = `known_gaps[${index}]`;
        if (!isRecord(gap) || typeof gap.id !== "string" ||
            !["owner-decision-required", "remote-settings-unverified"].includes(gap.status) ||
            typeof gap.description !== "string" || gap.description.length === 0) {
            errors.push(`${label} must have a stable id, recognized status and description`);
        }
    }

    return errors;
}

export function loadRepositoryLayout(root = ROOT) {
    const layoutPath = path.join(root, REGISTRY_PATH);
    const schemaPath = path.join(root, SCHEMA_PATH);
    const layout = JSON.parse(readFileSync(layoutPath, "utf8"));
    const schema = JSON.parse(readFileSync(schemaPath, "utf8"));
    return { layout, schema };
}

function main() {
    let loaded;
    try {
        loaded = loadRepositoryLayout(ROOT);
    } catch (error) {
        process.stderr.write(`repository layout: could not load registry/schema: ${error.message}\n`);
        process.exitCode = 1;
        return;
    }

    const errors = validateRepositoryLayout(loaded.layout, {
        root: ROOT,
        schema: loaded.schema
    });
    if (errors.length > 0) {
        for (const error of errors) process.stderr.write(`ERROR: ${error}\n`);
        process.exitCode = 1;
        return;
    }

    process.stdout.write(
        `Validated ${loaded.layout.entries.length} repository paths, ` +
        `${loaded.layout.planned_subsystems.length} planned subsystem gates and ` +
        `${loaded.layout.known_gaps.length} tracked governance gaps.\n`
    );
}

if (process.argv[1] && path.resolve(process.argv[1]) === fileURLToPath(import.meta.url)) {
    main();
}
