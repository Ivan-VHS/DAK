import fs from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";

const ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), "..");
const MATRIX_PATH = "evidence/requirements.v1.json";
const SCHEMA_PATH = "schemas/requirements-traceability.v1.schema.json";

function insideRoot(rootDir, relativePath) {
  if (typeof relativePath !== "string" || relativePath.length === 0 || path.isAbsolute(relativePath)) {
    throw new Error(`invalid repository-relative path: ${String(relativePath)}`);
  }
  const resolved = path.resolve(rootDir, relativePath);
  const prefix = rootDir.endsWith(path.sep) ? rootDir : rootDir + path.sep;
  if (resolved !== rootDir && !resolved.startsWith(prefix)) {
    throw new Error(`path escapes repository root: ${relativePath}`);
  }
  return resolved;
}

function readRepoFile(rootDir, relativePath) {
  const absolute = insideRoot(rootDir, relativePath);
  if (!fs.existsSync(absolute) || !fs.statSync(absolute).isFile()) {
    throw new Error(`missing evidence file: ${relativePath}`);
  }
  return fs.readFileSync(absolute, "utf8");
}

export function validateMatrix(matrix, rootDir = ROOT) {
  const errors = [];
  const fail = (message) => errors.push(message);
  if (matrix?.schema !== "dak.release-requirements/v1") fail("unsupported traceability schema");
  if (typeof matrix?.scope !== "string" || matrix.scope.trim() === "") fail("scope must be explicit");
  if (!Array.isArray(matrix?.requirements) || matrix.requirements.length === 0) {
    fail("requirements must be a non-empty array");
  }
  const requirements = Array.isArray(matrix?.requirements) ? matrix.requirements : [];
  const ids = new Set();
  const referencedTests = new Map();
  const testFiles = new Set();

  for (const req of requirements) {
    if (!req || typeof req !== "object") { fail("requirement must be an object"); continue; }
    if (!/^DAK-(?:[A-Z0-9]+-)+[0-9]{3}$/.test(req.id ?? "")) fail(`invalid requirement ID: ${req.id}`);
    if (ids.has(req.id)) fail(`duplicate requirement ID: ${req.id}`);
    ids.add(req.id);
    if (!req.title || !req.statement) fail(`${req.id}: title and statement are required`);

    try {
      const spec = readRepoFile(rootDir, req.normative?.file);
      if (!req.normative?.anchor || !spec.includes(req.normative.anchor)) {
        fail(`${req.id}: normative anchor not found in ${req.normative?.file}`);
      }
    } catch (error) { fail(`${req.id}: ${error.message}`); }

    for (const source of req.implementation ?? []) {
      try { readRepoFile(rootDir, source); }
      catch (error) { fail(`${req.id}: ${error.message}`); }
    }
    if (!Array.isArray(req.implementation) || req.implementation.length === 0) {
      fail(`${req.id}: at least one implementation path is required`);
    }

    for (const group of ["positive", "negative"]) {
      const cases = req.tests?.[group];
      if (!Array.isArray(cases) || cases.length === 0) {
        fail(`${req.id}: at least one ${group} test is required`);
        continue;
      }
      for (const item of cases) {
        if (!item?.path || !/^test_[A-Za-z0-9_]+$/.test(item?.symbol ?? "")) {
          fail(`${req.id}: malformed ${group} test reference`);
          continue;
        }
        const key = `${item.path}#${item.symbol}`;
        referencedTests.set(key, (referencedTests.get(key) ?? 0) + 1);
        testFiles.add(item.path);
        try {
          const source = readRepoFile(rootDir, item.path);
          const declaration = new RegExp(`\\b(?:static\\s+)?(?:int|void)\\s+${item.symbol}\\s*\\(`);
          if (!declaration.test(source)) fail(`${req.id}: test function not declared: ${key}`);
        } catch (error) { fail(`${req.id}: ${error.message}`); }
      }
    }

    try { readRepoFile(rootDir, req.verification?.workflow); }
    catch (error) { fail(`${req.id}: ${error.message}`); }
    if (!req.verification?.job || !req.verification?.command) {
      fail(`${req.id}: verification job and command must be recorded`);
    }
    if (req.status === "verified" && (!req.verification?.run_url || !req.verification?.commit_sha)) {
      fail(`${req.id}: verified status requires immutable run_url and commit_sha evidence`);
    }
  }

  for (const testPath of testFiles) {
    try {
      const source = readRepoFile(rootDir, testPath);
      const declarations = [...source.matchAll(/\bstatic\s+(?:int|void)\s+(test_[A-Za-z0-9_]+)\s*\(/g)]
        .map((match) => match[1]);
      for (const symbol of declarations) {
        if (!referencedTests.has(`${testPath}#${symbol}`)) {
          fail(`orphan test without a requirement: ${testPath}#${symbol}`);
        }
      }
    } catch (error) { fail(error.message); }
  }

  try {
    const schema = JSON.parse(readRepoFile(rootDir, SCHEMA_PATH));
    if (schema.$id !== "https://ivan-vhs.github.io/DAK/schemas/requirements-traceability.v1.schema.json") {
      fail("traceability schema has an unexpected $id");
    }
    readRepoFile(rootDir, MATRIX_PATH);
  } catch (error) { fail(error.message); }

  if (errors.length) throw new Error(`Traceability validation failed:\n- ${errors.join("\n- ")}`);
  return {
    requirementCount: requirements.length,
    referencedTestCount: referencedTests.size,
    testFileCount: testFiles.size,
    statusCounts: Object.fromEntries(
      [...new Set(requirements.map((item) => item.status))].map((status) => [
        status,
        requirements.filter((item) => item.status === status).length
      ])
    )
  };
}

export function validateTraceability(rootDir = ROOT) {
  const matrix = JSON.parse(readRepoFile(rootDir, MATRIX_PATH));
  return validateMatrix(matrix, rootDir);
}

if (process.argv[1] && path.resolve(process.argv[1]) === fileURLToPath(import.meta.url)) {
  try {
    const summary = validateTraceability();
    console.log(`Traceability OK: ${summary.requirementCount} requirements, ${summary.referencedTestCount} test functions, ${summary.testFileCount} files.`);
    console.log(`Statuses: ${JSON.stringify(summary.statusCounts)}`);
  } catch (error) {
    console.error(error.message);
    process.exitCode = 1;
  }
}
