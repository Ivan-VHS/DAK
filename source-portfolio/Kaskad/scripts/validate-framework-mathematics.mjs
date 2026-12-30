import { readFileSync } from "node:fs";
import { resolve } from "node:path";
import { fileURLToPath } from "node:url";

const TERM_CATEGORIES = new Set(["frame", "work", "workframe", "framework", "hierarchy", "relation", "process"]);

export function validateFrameworkSystem(document) {
  const errors = [];
  const fail = (message) => errors.push(message);
  if (!document || typeof document !== "object" || Array.isArray(document)) {
    return { errors: ["registry root must be an object"] };
  }

  if (document.schema_version !== "1.0.0") fail("unsupported schema_version");
  if (document.system_id !== "KFW") fail("system_id must be KFW");
  if (document.specification_version !== "0.1.0") fail("unsupported specification_version");
  if (document.status !== "proposed_formal_research_model") fail("formal status must remain explicit");
  if (document.independent_from_k3 !== true) fail("KFW must remain independent from K3");

  const vocabulary = document.source_vocabulary;
  if (!vocabulary || !Array.isArray(vocabulary.rows)) {
    fail("source_vocabulary.rows must be an array");
  }

  const sourceTerms = [];
  if (vocabulary && Array.isArray(vocabulary.rows)) {
    if (vocabulary.rows.length !== 20) fail("source vocabulary must retain exactly 20 rows");
    for (const [index, row] of vocabulary.rows.entries()) {
      if (!Array.isArray(row) || row.length !== 3 || row.some((value) => typeof value !== "string" || !value.trim())) {
        fail("source_vocabulary.rows[" + index + "] must contain exactly three non-empty terms");
        continue;
      }
      sourceTerms.push(...row);
    }
    if (sourceTerms.length !== 60) fail("source vocabulary must preserve all 60 term occurrences");
    if (vocabulary.token_occurrences !== 60) fail("token_occurrences must be 60");
  }

  const uniqueSourceTerms = new Set(sourceTerms);
  if (vocabulary && vocabulary.unique_term_count !== uniqueSourceTerms.size) {
    fail("unique_term_count does not match normalized source vocabulary");
  }

  const actualDuplicates = new Map();
  for (const term of sourceTerms) actualDuplicates.set(term, (actualDuplicates.get(term) || 0) + 1);
  const duplicateRows = vocabulary && Array.isArray(vocabulary.duplicate_counts) ? vocabulary.duplicate_counts : [];
  const expectedDuplicates = [...actualDuplicates.entries()].filter(([, count]) => count > 1).sort(([a], [b]) => a.localeCompare(b));
  const declaredDuplicates = duplicateRows.map((entry) => [entry.surface, entry.occurrences]).sort(([a], [b]) => String(a).localeCompare(String(b)));
  if (JSON.stringify(expectedDuplicates) !== JSON.stringify(declaredDuplicates)) {
    fail("duplicate_counts must exactly match repeated source terms");
  }

  const terms = Array.isArray(document.terms) ? document.terms : [];
  if (!Array.isArray(document.terms)) fail("terms must be an array");
  const termIds = new Set();
  const surfaces = new Set();
  for (const [index, term] of terms.entries()) {
    if (!term || typeof term !== "object") {
      fail("terms[" + index + "] must be an object");
      continue;
    }
    for (const key of ["id", "surface", "english", "category", "definition_ref", "definition"]) {
      if (typeof term[key] !== "string" || !term[key].trim()) fail("terms[" + index + "]." + key + " must be non-empty");
    }
    if (term.category && !TERM_CATEGORIES.has(term.category)) fail("terms[" + index + "] has an unsupported category");
    if (term.id && termIds.has(term.id)) fail("duplicate term id: " + term.id);
    if (term.surface && surfaces.has(term.surface)) fail("duplicate canonical surface term: " + term.surface);
    if (term.id) termIds.add(term.id);
    if (term.surface) surfaces.add(term.surface);
  }
  if (terms.length !== uniqueSourceTerms.size) fail("term registry must contain every unique source term exactly once");
  for (const term of uniqueSourceTerms) {
    if (!surfaces.has(term)) fail("source term is missing from registry: " + term);
  }
  for (const term of surfaces) {
    if (!uniqueSourceTerms.has(term)) fail("registry contains a term not present in source vocabulary: " + term);
  }

  const uniqueIds = (items, label) => {
    if (!Array.isArray(items)) {
      fail(label + " must be an array");
      return new Set();
    }
    const ids = new Set();
    for (const [index, item] of items.entries()) {
      if (!item || typeof item.id !== "string" || !item.id) {
        fail(label + "[" + index + "] needs an id");
      } else if (ids.has(item.id)) {
        fail(label + " contains duplicate id " + item.id);
      } else {
        ids.add(item.id);
      }
    }
    return ids;
  };

  const axiomIds = uniqueIds(document.axioms, "axioms");
  const operatorIds = uniqueIds(document.operators, "operators");
  const lawIds = uniqueIds(document.laws, "laws");
  const theoremIds = uniqueIds(document.theorems, "theorems");
  if (axiomIds.size < 10) fail("the KFW profile must retain its ten declared axioms");

  if (!Array.isArray(document.relations)) {
    fail("relations must be an array");
  } else {
    for (const [index, relation] of document.relations.entries()) {
      if (!relation || !termIds.has(relation.from)) fail("relations[" + index + "] has unknown source term");
      if (!relation || !termIds.has(relation.to)) fail("relations[" + index + "] has unknown target term");
      if (!relation || typeof relation.kind !== "string" || !relation.kind) fail("relations[" + index + "] needs a relation kind");
    }
  }

  if (Array.isArray(document.theorems)) {
    const evidenceIds = new Set([...axiomIds, ...lawIds]);
    for (const theorem of document.theorems) {
      if (!Array.isArray(theorem.depends_on)) {
        fail("theorem " + theorem.id + " must declare dependencies");
        continue;
      }
      for (const dependency of theorem.depends_on) {
        if (!evidenceIds.has(dependency)) fail("theorem " + theorem.id + " references unknown axiom/law " + dependency);
      }
    }
  }

  const boundaries = document.boundaries;
  if (!boundaries || boundaries.k3_axioms_changed !== false ||
      boundaries.k3_radix_changed !== false || boundaries.k3_syntax_changed !== false ||
      boundaries.shared_repository_does_not_imply_shared_axioms !== true ||
      boundaries.no_absolute_universal_frame !== true) {
    fail("KFW/K3 separation or non-universal-frame boundary has been weakened");
  }
  if (!Array.isArray(document.open_obligations) || document.open_obligations.length === 0) {
    fail("open proof obligations must remain explicit");
  }

  return {
    errors,
    sourceOccurrences: sourceTerms.length,
    uniqueSourceTerms: uniqueSourceTerms.size,
    termCount: terms.length,
    relationCount: Array.isArray(document.relations) ? document.relations.length : 0,
    axiomCount: axiomIds.size,
    operatorCount: operatorIds.size,
    lawCount: lawIds.size,
    theoremCount: theoremIds.size
  };
}

async function main() {
  const registryPath = resolve("docs/FRAMEWORK_SYSTEM.v1.json");
  let document;
  try {
    document = JSON.parse(readFileSync(registryPath, "utf8"));
  } catch (error) {
    process.stderr.write("KFW validation: cannot read registry: " + error.message + "\n");
    process.exitCode = 2;
    return;
  }
  const result = validateFrameworkSystem(document);
  if (result.errors.length) {
    for (const error of result.errors) process.stderr.write("KFW validation: " + error + "\n");
    process.exitCode = 1;
    return;
  }
  process.stdout.write(
    "KFW registry: " + result.termCount + " terms from " + result.sourceOccurrences +
    " source occurrences; " + result.axiomCount + " axioms; " + result.relationCount +
    " typed relations; " + result.theoremCount + " result records.\n"
  );
  process.stdout.write("Structural integrity passed. This is not a proof of mathematical consistency or truth.\n");
}

if (process.argv[1] && fileURLToPath(import.meta.url) === resolve(process.argv[1])) {
  main().catch((error) => {
    process.stderr.write("KFW validation failed: " + error.message + "\n");
    process.exitCode = 2;
  });
}
