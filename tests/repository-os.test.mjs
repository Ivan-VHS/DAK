import test from "node:test";
import assert from "node:assert/strict";
import { validateRepositoryOs } from "../tools/validate_repository_os.mjs";

test("Repository OS registry and all local adapter contracts are present", () => {
  assert.deepEqual(validateRepositoryOs(), []);
});
