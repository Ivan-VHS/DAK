import test from "node:test";
import assert from "node:assert/strict";
import { webcrypto } from "node:crypto";

import {
  advanceTick,
  bindResult,
  createLedger,
  exportCapsule,
  forgePact,
  fulfillLedgerPact,
  fulfillPact,
  importCapsule,
  ledgerScore,
  nextPactId,
  registerPact,
  sealLedgerPact,
  sealPact,
  validateLedger
} from "../seamvault.js";

function valueOf(result) {
  assert.equal(result.ok, true, result.error?.message);
  return result.value;
}

function buildFulfilledLedger() {
  let ledger = createLedger(20261205);
  const draft = valueOf(forgePact({
    id: nextPactId(ledger),
    title: "Ship the sealed release",
    weight: 90,
    deadlineTick: 10,
    originSeed: ledger[1]
  }));
  ledger = valueOf(registerPact(ledger, draft));
  ledger = valueOf(sealLedgerPact(ledger, draft[1]));
  ledger = valueOf(advanceTick(ledger));
  ledger = valueOf(fulfillLedgerPact(ledger, draft[1], "release artifact verified"));
  return ledger;
}

test("pact creation rejects malformed title, weight, deadline and dependency data", () => {
  assert.equal(forgePact({ id:"a", title:"", weight:50, deadlineTick:1, originSeed:1 }).ok, false);
  assert.equal(forgePact({ id:"a", title:"valid", weight:101, deadlineTick:1, originSeed:1 }).ok, false);
  assert.equal(forgePact({ id:"a", title:"valid", weight:50, deadlineTick:0, originSeed:1 }).ok, false);
  assert.equal(forgePact({ id:"a", title:"valid", weight:50, deadlineTick:1, originSeed:1, dependencies:["x","x"] }).ok, false);
});

test("seal is explicit and fulfillment requires evidence", () => {
  const pact = valueOf(forgePact({ id:"a", title:"A pact", weight:20, deadlineTick:4, originSeed:1 }));
  assert.equal(fulfillPact(pact, 1, "proof").ok, false);
  const sealed = valueOf(sealPact(pact));
  assert.equal(fulfillPact(sealed, 1, "").ok, false);
  assert.equal(fulfillPact(sealed, 1, "receipt checked").ok, true);
  assert.equal(sealPact(sealed).ok, false);
});

test("ledger requires earlier sealed dependencies, producing a deterministic DAG", () => {
  let ledger = createLedger(77);
  const first = valueOf(forgePact({id:"root",title:"Root",weight:10,deadlineTick:5,originSeed:77}));
  ledger = valueOf(registerPact(ledger, first));
  assert.equal(registerPact(ledger, valueOf(forgePact({
    id:"child", title:"Child", weight:20, deadlineTick:5, originSeed:77, dependencies:["root"]
  }))).ok, false);
  ledger = valueOf(sealLedgerPact(ledger, "root"));
  const child = valueOf(forgePact({
    id:"child", title:"Child", weight:20, deadlineTick:5, originSeed:77, dependencies:["root"]
  }));
  ledger = valueOf(registerPact(ledger, child));
  assert.equal(validateLedger(ledger).ok, true);
  const reordered = [ledger[0],ledger[1],ledger[2],[ledger[3][1],ledger[3][0]],ledger[4],ledger[5]];
  assert.equal(validateLedger(reordered).ok, false);
});

test("PactResult is bound once and the ledger score is deterministic", () => {
  const ledger = buildFulfilledLedger();
  assert.equal(valueOf(ledgerScore(ledger)), 90);
  assert.equal(ledger[4].length, 1);
  const duplicate = bindResult(ledger, ledger[4][0]);
  assert.equal(duplicate.ok, false);
});

test("deadline breach voids the pact", () => {
  const draft = valueOf(forgePact({id:"late",title:"Late",weight:1,deadlineTick:1,originSeed:9}));
  const sealed = valueOf(sealPact(draft));
  assert.equal(fulfillPact(sealed, 2, "late proof").ok, false);
});

test("capsule export is deterministic and import verifies SHA-256", async () => {
  const ledger = buildFulfilledLedger();
  const first = valueOf(await exportCapsule(ledger, webcrypto));
  const second = valueOf(await exportCapsule(ledger, webcrypto));
  assert.equal(first, second);
  const imported = valueOf(await importCapsule(first, webcrypto));
  assert.deepEqual(imported, ledger);
  assert.equal((await importCapsule(first.replace("release artifact verified", "tampered"), webcrypto)).ok, false);
});

test("capsule schema and size boundaries fail closed", async () => {
  assert.equal((await importCapsule("{", webcrypto)).ok, false);
  assert.equal((await importCapsule(" ".repeat(16 * 1024 * 1024 + 1), webcrypto)).ok, false);
});
