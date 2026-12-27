import { readFileSync } from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";

const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), "..");
const manifest = JSON.parse(readFileSync(path.join(root, "spec/conformance/abi-layout/manifest.v1.json"), "utf8"));
const profile = JSON.parse(readFileSync(path.join(root, "spec/targets/x86_64-sysv64-freestanding-noalloc.v1.json"), "utf8"));
const source = readFileSync(path.join(root, "tests/test_abi_layout.c"), "utf8");
const ids = new Set();

if (manifest.schema !== "pytyliki.abi-layout-conformance/v1" || manifest.suite_version !== "1.0.0") {
  throw new Error("unsupported ABI layout conformance manifest");
}
if (profile.schema !== "pytyliki.target-profile/v1" || profile.architecture !== "x86_64" ||
    profile.data_model !== "LP64" || profile.calling_convention !== "sysv64" ||
    profile.object_format !== "ELF64" || profile.execution_model !== "freestanding" ||
    profile.allocator !== "none" || profile.no_alloc !== true) {
  throw new Error("x86_64 SysV freestanding/no_alloc profile drift");
}
for (const item of manifest.cases) {
  if (ids.has(item.id)) throw new Error("duplicate conformance case: " + item.id);
  ids.add(item.id);
  if (!source.includes("static void " + item.test + "(")) {
    throw new Error("missing C conformance function: " + item.test);
  }
  if (!["positive", "negative"].includes(item.kind)) {
    throw new Error("invalid case kind: " + item.id);
  }
}
if (manifest.cases.length < 8 || !manifest.cases.some((item) => item.kind === "positive") ||
    !manifest.cases.some((item) => item.kind === "negative")) {
  throw new Error("conformance corpus is incomplete");
}
process.stdout.write("PYTYLIKI_ABI_LAYOUT_MANIFEST:PASS cases=" + manifest.cases.length + "\n");
