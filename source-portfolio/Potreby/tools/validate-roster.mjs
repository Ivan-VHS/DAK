import fs from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";

const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), "..");
const rosterPath = path.join(root, "content", "roster.json");
const roster = JSON.parse(fs.readFileSync(rosterPath, "utf8"));
const errors = [];

if (roster.characters?.length !== 15) errors.push(`Expected 15 characters, got ${roster.characters?.length ?? 0}.`);
const ids = new Set();
for (const character of roster.characters ?? []) {
  if (ids.has(character.id)) errors.push(`Duplicate character id '${character.id}'.`);
  ids.add(character.id);

  const comboCount = character.combos?.length ?? 0;
  if (comboCount < 3 || comboCount > 10) errors.push(`${character.id}: expected 3-10 combos, got ${comboCount}.`);
  for (const combo of character.combos ?? []) {
    if (!Array.isArray(combo.inputs) || combo.inputs.length < 3 || combo.inputs.length > 10) {
      errors.push(`${character.id}/${combo.id}: combo must contain 3-10 inputs.`);
    }
    if (!combo.animation) errors.push(`${character.id}/${combo.id}: missing animation id.`);
  }

  for (const animationId of roster.requiredAnimations ?? []) {
    if (!character.animationIds?.includes(animationId)) {
      errors.push(`${character.id}: missing animation '${animationId}'.`);
    }
  }
}

if (errors.length) {
  console.error("Roster validation failed:\n- " + errors.join("\n- "));
  process.exitCode = 1;
} else {
  console.log(`Roster OK: ${roster.characters.length} characters; ${roster.requiredAnimations.length} required animation states; 3 combos per character.`);
}
