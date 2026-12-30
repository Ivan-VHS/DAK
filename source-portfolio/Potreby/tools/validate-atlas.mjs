import fs from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";

const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), "..");
const manifestPath = path.resolve(process.argv[2] ?? path.join(root, "content", "atlas-manifest.template.json"));
const manifest = JSON.parse(fs.readFileSync(manifestPath, "utf8"));
const errors = [];

if (manifest.schemaVersion !== 1) errors.push("schemaVersion must be 1.");
if (!manifest.image) errors.push("image path is missing.");
if (!Number.isInteger(manifest.width) || manifest.width <= 0) errors.push("width must be a positive integer.");
if (!Number.isInteger(manifest.height) || manifest.height <= 0) errors.push("height must be a positive integer.");
if (!manifest.frames || typeof manifest.frames !== "object") errors.push("frames must be an object.");
if (!Array.isArray(manifest.characters)) errors.push("characters must be an array.");

if (manifest.frames && Array.isArray(manifest.characters)) {
  const frameIds = new Set(Object.keys(manifest.frames));
  for (const character of manifest.characters) {
    for (const [animationId, animation] of Object.entries(character.animations ?? {})) {
      if (!Array.isArray(animation.frames) || animation.frames.length === 0) {
        errors.push(`${character.id}/${animationId}: no frames assigned yet.`);
        continue;
      }
      for (const id of animation.frames) {
        if (!frameIds.has(id)) errors.push(`${character.id}/${animationId}: unknown frame '${id}'.`);
      }
    }
  }
}

if (errors.length) {
  console.error("Atlas validation failed:\n- " + errors.join("\n- "));
  process.exitCode = 1;
} else {
  console.log(`Atlas manifest OK: ${manifest.characters.length} characters, ${Object.keys(manifest.frames).length} frames.`);
}
