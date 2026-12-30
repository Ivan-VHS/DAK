#!/usr/bin/env node
import { readFile, writeFile, mkdir } from "node:fs/promises";
import { resolve, dirname } from "node:path";
import { fileURLToPath } from "node:url";

const root = resolve(fileURLToPath(new URL("..", import.meta.url)));
const write = process.argv.includes("--write");
const files = [
  "locale-runtime.v1.js",
  "language-pack-runtime.v1.js",
  "languages.v1.json",
  "catalogs.v1.json",
  "mora.v1.json"
];

let failed = false;
for (const name of files) {
  const canonicalPath = resolve(root, "i18n", name);
  const mirrorPath = resolve(root, "mora", "i18n", name);
  const canonical = await readFile(canonicalPath);
  if (write) {
    await mkdir(dirname(mirrorPath), { recursive: true });
    await writeFile(mirrorPath, canonical);
    console.log("i18n mirror updated: mora/i18n/" + name);
    continue;
  }

  let mirror;
  try {
    mirror = await readFile(mirrorPath);
  } catch {
    console.error("i18n mirror is missing: mora/i18n/" + name);
    failed = true;
    continue;
  }
  if (!canonical.equals(mirror)) {
    console.error("i18n mirror is stale: mora/i18n/" + name);
    failed = true;
  }
}
if (failed) process.exitCode = 1;
else console.log("i18n mirror verified: " + files.length + " browser assets are byte-identical.");
