import fs from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";
import { compileThemeTokens } from "./build-theme-tokens.mjs";

const here = path.dirname(fileURLToPath(import.meta.url));
const root = path.resolve(here, "../..");
const tokenPath = path.join(root, "design-system/dak-shell.tokens.v1.json");
const buildRoot = path.join(root, "build/dak-shell-theme-tokens");
const runtimeRoot = path.join(root, "design-system/dak-shell/qt");
const tokens = JSON.parse(fs.readFileSync(tokenPath, "utf8"));
const generated = compileThemeTokens(tokens, buildRoot);
const qtFiles = generated.filter((file) => file.startsWith("qt/"));
fs.mkdirSync(runtimeRoot, { recursive: true });
for (const relative of qtFiles) {
  const source = path.join(buildRoot, relative);
  const destination = path.join(runtimeRoot, path.basename(relative));
  fs.copyFileSync(source, destination);
}
console.log("Prepared " + qtFiles.length + " Mora runtime themes in " + runtimeRoot);