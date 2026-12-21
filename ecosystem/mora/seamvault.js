export const PACT_SCHEMA = "seamvault.pact.v1";
export const RESULT_SCHEMA = "seamvault.result.v1";
export const LEDGER_SCHEMA = "seamvault.ledger.v1";
export const EVENT_SCHEMA = "seamvault.event.v1";
export const CAPSULE_SCHEMA = "seamvault.capsule.v1";
export const CAPSULE_VERSION = "1.0.0";
export const RELEASE_CODE = "SV-100-OMEGA";
export const DEFAULT_SEED = 20261205;
export const MAX_PACTS = 10000;
export const MAX_RESULTS = 10000;
export const MAX_HISTORY = 50000;
export const MAX_CAPSULE_BYTES = 16 * 1024 * 1024;
export const MAX_TITLE_LENGTH = 120;
export const MAX_EVIDENCE_LENGTH = 4096;

const ok = (value) => ({ ok: true, value });
const fail = (code, message) => ({ ok: false, error: { code, message } });
const isInteger = (value, min, max) =>
  Number.isSafeInteger(value) && value >= min && value <= max;
const isText = (value, max) =>
  typeof value === "string" && value.length > 0 && value.length <= max;

export function createLedger(seed = DEFAULT_SEED) {
  if (!isInteger(seed, 0, Number.MAX_SAFE_INTEGER)) {
    throw new TypeError("Seed must be a non-negative safe integer.");
  }
  return [LEDGER_SCHEMA, seed, 0, [], [], []];
}

export function nextPactId(ledger) {
  const checked = validateLedger(ledger);
  if (!checked.ok) throw new TypeError(checked.error.message);
  return "sv-" + ledger[1] + "-" + String(ledger[3].length + 1).padStart(6, "0");
}

export function validatePact(pact) {
  if (!Array.isArray(pact) || pact.length !== 8 || pact[0] !== PACT_SCHEMA) {
    return fail("SV-Pact-0001", "Unsupported pact schema or field count.");
  }
  if (!isText(pact[1], 128) || !/^[a-zA-Z0-9._-]+$/.test(pact[1])) {
    return fail("SV-Pact-0002", "Pact identifier is invalid.");
  }
  if (!isText(pact[2], MAX_TITLE_LENGTH) || pact[2].trim() !== pact[2]) {
    return fail("SV-Pact-0003", "Pact title must contain 1..120 trimmed characters.");
  }
  if (!isInteger(pact[3], 1, 100)) {
    return fail("SV-Pact-0004", "Pact weight must be an integer from 1 through 100.");
  }
  if (!isInteger(pact[4], 1, Number.MAX_SAFE_INTEGER)) {
    return fail("SV-Pact-0005", "Deadline must be a positive safe tick.");
  }
  if (typeof pact[5] !== "boolean") {
    return fail("SV-Pact-0006", "Pact seal state must be boolean.");
  }
  if (!isInteger(pact[6], 0, Number.MAX_SAFE_INTEGER)) {
    return fail("SV-Pact-0007", "Origin seed must be a non-negative safe integer.");
  }
  if (!Array.isArray(pact[7]) || pact[7].length > 64 ||
      pact[7].some((id) => !isText(id, 128) || !/^[a-zA-Z0-9._-]+$/.test(id)) ||
      new Set(pact[7]).size !== pact[7].length) {
    return fail("SV-Pact-0008", "Dependencies must be a unique list of at most 64 valid identifiers.");
  }
  return ok(pact);
}

export function forgePact({ id, title, weight, deadlineTick, originSeed, dependencies = [] }) {
  const pact = [
    PACT_SCHEMA,
    id,
    typeof title === "string" ? title.trim() : title,
    weight,
    deadlineTick,
    false,
    originSeed,
    Array.isArray(dependencies) ? [...dependencies] : dependencies
  ];
  const checked = validatePact(pact);
  return checked.ok ? ok(pact) : checked;
}

export function sealPact(pact) {
  const checked = validatePact(pact);
  if (!checked.ok) return checked;
  if (pact[5]) return fail("SV-Pact-0010", "Pact is already sealed.");
  const sealed = [...pact];
  sealed[5] = true;
  return ok(sealed);
}

export function adjudicatePact(pact, currentTick) {
  const checked = validatePact(pact);
  if (!checked.ok) return checked;
  if (!isInteger(currentTick, 0, Number.MAX_SAFE_INTEGER)) {
    return fail("SV-Pact-0011", "Current tick must be a non-negative safe integer.");
  }
  if (!pact[5]) return fail("SV-Pact-0012", "Unsealed pact has no force.");
  if (currentTick > pact[4]) return fail("SV-Pact-0013", "Deadline exceeded; pact is void.");
  return ok("admitted-for-fulfillment");
}

export function fulfillPact(pact, currentTick, evidence) {
  const admitted = adjudicatePact(pact, currentTick);
  if (!admitted.ok) return admitted;
  if (!isText(evidence, MAX_EVIDENCE_LENGTH) || evidence.trim() !== evidence) {
    return fail("SV-Pact-0014", "Fulfillment requires concise, non-empty evidence.");
  }
  return ok([
    RESULT_SCHEMA,
    pact[1],
    currentTick,
    pact[3],
    evidence,
    "fulfilled"
  ]);
}

function appendEvent(ledger, kind, pactId = "") {
  const history = [...ledger[5], [
    EVENT_SCHEMA,
    ledger[5].length + 1,
    ledger[2],
    kind,
    pactId
  ]];
  return [ledger[0], ledger[1], ledger[2], ledger[3], ledger[4], history];
}

export function validateLedger(ledger) {
  if (!Array.isArray(ledger) || ledger.length !== 6 || ledger[0] !== LEDGER_SCHEMA) {
    return fail("SV-Ledger-0001", "Unsupported ledger schema or field count.");
  }
  if (!isInteger(ledger[1], 0, Number.MAX_SAFE_INTEGER) ||
      !isInteger(ledger[2], 0, Number.MAX_SAFE_INTEGER)) {
    return fail("SV-Ledger-0002", "Ledger seed and tick must be non-negative safe integers.");
  }
  const [pacts, results, history] = [ledger[3], ledger[4], ledger[5]];
  if (!Array.isArray(pacts) || pacts.length > MAX_PACTS ||
      !Array.isArray(results) || results.length > MAX_RESULTS ||
      !Array.isArray(history) || history.length > MAX_HISTORY) {
    return fail("SV-Ledger-0003", "Ledger collection limit exceeded or collection is malformed.");
  }

  const known = new Map();
  for (let index = 0; index < pacts.length; index += 1) {
    const pact = pacts[index];
    const checked = validatePact(pact);
    if (!checked.ok) return checked;
    if (known.has(pact[1])) return fail("SV-Ledger-0004", "Duplicate pact identifier.");
    if (pact[6] !== ledger[1]) return fail("SV-Ledger-0005", "Pact origin seed differs from the ledger seed.");
    for (const dependency of pact[7]) {
      const prior = known.get(dependency);
      if (!prior || prior[5] !== true) {
        return fail("SV-Ledger-0006", "Dependencies must reference an earlier sealed pact; this rule guarantees a DAG.");
      }
    }
    known.set(pact[1], pact);
  }

  const resultIds = new Set();
  for (const result of results) {
    if (!Array.isArray(result) || result.length !== 6 || result[0] !== RESULT_SCHEMA ||
        !isText(result[1], 128) ||
        !isInteger(result[2], 0, ledger[2]) ||
        !isInteger(result[3], 1, 100) ||
        !isText(result[4], MAX_EVIDENCE_LENGTH) || result[4].trim().length === 0 ||
        result[5] !== "fulfilled") {
      return fail("SV-Ledger-0007", "Malformed PactResult in the ledger.");
    }
    const pact = known.get(result[1]);
    if (!pact || pact[5] !== true || pact[3] !== result[3]) {
      return fail("SV-Ledger-0008", "PactResult does not match a sealed ledger pact.");
    }
    if (resultIds.has(result[1])) return fail("SV-Ledger-0009", "A pact may have only one fulfillment result.");
    resultIds.add(result[1]);
  }

  for (let index = 0; index < history.length; index += 1) {
    const event = history[index];
    if (!Array.isArray(event) || event.length !== 5 || event[0] !== EVENT_SCHEMA ||
        event[1] !== index + 1 || !isInteger(event[2], 0, ledger[2]) ||
        !isText(event[3], 64) || typeof event[4] !== "string" || event[4].length > 128) {
      return fail("SV-Ledger-0010", "Ledger history sequence or event envelope is invalid.");
    }
  }
  return ok(ledger);
}

export function registerPact(ledger, pact) {
  const validLedger = validateLedger(ledger);
  if (!validLedger.ok) return validLedger;
  const validPact = validatePact(pact);
  if (!validPact.ok) return validPact;
  if (ledger[3].length >= MAX_PACTS) return fail("SV-Ledger-0011", "Pact limit reached.");
  if (ledger[5].length >= MAX_HISTORY) return fail("SV-Ledger-0012", "Event history limit reached.");
  if (pact[5] === true) return fail("SV-Ledger-0013", "A newly registered pact must be unsealed.");
  if (pact[6] !== ledger[1]) return fail("SV-Ledger-0011", "Pact origin seed differs from the ledger seed.");
  if (ledger[3].some((entry) => entry[1] === pact[1])) {
    return fail("SV-Ledger-0012", "Pact identifier already exists.");
  }
  const known = new Map(ledger[3].map((entry) => [entry[1], entry]));
  for (const dependency of pact[7]) {
    const prior = known.get(dependency);
    if (!prior || prior[5] !== true) {
      return fail("SV-Ledger-0013", "A dependency must be an existing sealed pact.");
    }
  }
  const next = [
    ledger[0],
    ledger[1],
    ledger[2],
    [...ledger[3], [...pact]],
    ledger[4],
    ledger[5]
  ];
  return ok(appendEvent(next, "pact-forged", pact[1]));
}

export function sealLedgerPact(ledger, pactId) {
  const checked = validateLedger(ledger);
  if (!checked.ok) return checked;
  if (ledger[5].length >= MAX_HISTORY) return fail("SV-Ledger-0014", "Event history limit reached.");
  const index = ledger[3].findIndex((pact) => pact[1] === pactId);
  if (index < 0) return fail("SV-Ledger-0014", "Pact does not exist.");
  const sealed = sealPact(ledger[3][index]);
  if (!sealed.ok) return sealed;
  const pacts = [...ledger[3]];
  pacts[index] = sealed.value;
  const next = [ledger[0], ledger[1], ledger[2], pacts, ledger[4], ledger[5]];
  return ok(appendEvent(next, "pact-sealed", pactId));
}

export function advanceTick(ledger) {
  const checked = validateLedger(ledger);
  if (!checked.ok) return checked;
  if (ledger[5].length >= MAX_HISTORY) return fail("SV-Ledger-0015", "Event history limit reached.");
  if (ledger[2] >= Number.MAX_SAFE_INTEGER) {
    return fail("SV-Ledger-0015", "Ledger tick counter is exhausted.");
  }
  const next = [ledger[0], ledger[1], ledger[2] + 1, ledger[3], ledger[4], ledger[5]];
  return ok(appendEvent(next, "tick-advanced"));
}

export function bindResult(ledger, pactResult) {
  const checked = validateLedger(ledger);
  if (!checked.ok) return checked;
  if (ledger[4].length >= MAX_RESULTS) return fail("SV-Ledger-0016", "Result limit reached.");
  if (ledger[5].length >= MAX_HISTORY) return fail("SV-Ledger-0017", "Event history limit reached.");
  if (!Array.isArray(pactResult) || pactResult.length !== 6 ||
      pactResult[0] !== RESULT_SCHEMA || pactResult[5] !== "fulfilled") {
    return fail("SV-Ledger-0016", "Only a valid fulfilled PactResult may enter the ledger.");
  }
  const pact = ledger[3].find((entry) => entry[1] === pactResult[1]);
  if (!pact || pact[5] !== true || pact[3] !== pactResult[3]) {
    return fail("SV-Ledger-0017", "PactResult references no matching sealed pact.");
  }
  if (ledger[4].some((entry) => entry[1] === pactResult[1])) {
    return fail("SV-Ledger-0018", "Pact already has a fulfillment result.");
  }
  if (!isInteger(pactResult[2], 0, ledger[2]) ||
      !isText(pactResult[4], MAX_EVIDENCE_LENGTH) || pactResult[4].trim().length === 0) {
    return fail("SV-Ledger-0019", "PactResult tick or evidence is invalid.");
  }
  const next = [
    ledger[0],
    ledger[1],
    ledger[2],
    ledger[3],
    [...ledger[4], [...pactResult]],
    ledger[5]
  ];
  return ok(appendEvent(next, "pact-fulfilled", pactResult[1]));
}

export function fulfillLedgerPact(ledger, pactId, evidence) {
  const checked = validateLedger(ledger);
  if (!checked.ok) return checked;
  const pact = ledger[3].find((entry) => entry[1] === pactId);
  if (!pact) return fail("SV-Ledger-0020", "Pact does not exist.");
  const result = fulfillPact(pact, ledger[2], evidence);
  if (!result.ok) return result;
  return bindResult(ledger, result.value);
}

export function ledgerScore(ledger) {
  const checked = validateLedger(ledger);
  if (!checked.ok) return checked;
  let score = 0;
  for (const result of ledger[4]) {
    score += result[3];
    if (!Number.isSafeInteger(score)) return fail("SV-Ledger-0021", "Ledger score exceeds safe integer range.");
  }
  return ok(score);
}

export function ledgerReport(ledger) {
  const checked = validateLedger(ledger);
  if (!checked.ok) return checked;
  const score = ledgerScore(ledger);
  if (!score.ok) return score;
  return ok({
    schema: "seamvault.report.v1",
    seed: ledger[1],
    tick: ledger[2],
    pact_count: ledger[3].length,
    fulfilled_count: ledger[4].length,
    score: score.value
  });
}

export function pactState(ledger, pact) {
  if (ledger[4].some((result) => result[1] === pact[1])) return "fulfilled";
  if (ledger[2] > pact[4]) return "void";
  return pact[5] ? "sealed" : "draft";
}

function canonicalJson(value) {
  if (Array.isArray(value)) return "[" + value.map(canonicalJson).join(",") + "]";
  if (value && typeof value === "object") {
    return "{" + Object.keys(value).sort().map((key) =>
      JSON.stringify(key) + ":" + canonicalJson(value[key])
    ).join(",") + "}";
  }
  return JSON.stringify(value);
}

async function sha256Hex(value, cryptoApi) {
  if (!cryptoApi || !cryptoApi.subtle || typeof TextEncoder === "undefined") {
    throw new Error("WebCrypto SHA-256 is unavailable in this context.");
  }
  const bytes = new TextEncoder().encode(value);
  const digest = await cryptoApi.subtle.digest("SHA-256", bytes);
  return Array.from(new Uint8Array(digest), (byte) => byte.toString(16).padStart(2, "0")).join("").toUpperCase();
}

export async function exportCapsule(ledger, cryptoApi = globalThis.crypto) {
  const checked = validateLedger(ledger);
  if (!checked.ok) return checked;
  const payload = {
    schema: CAPSULE_SCHEMA,
    version: CAPSULE_VERSION,
    build_code: RELEASE_CODE,
    seed: ledger[1],
    ledger
  };
  try {
    const digest = await sha256Hex(canonicalJson(payload), cryptoApi);
    const envelope = {
      ...payload,
      integrity: { algorithm: "SHA-256", digest }
    };
    const serialized = canonicalJson(envelope) + "\n";
    if (new TextEncoder().encode(serialized).byteLength > MAX_CAPSULE_BYTES) {
      return fail("SV-Capsule-0001", "Capsule exceeds the 16 MiB export limit.");
    }
    return ok(serialized);
  } catch (error) {
    return fail("SV-Capsule-0002", error.message || "Capsule digest could not be created.");
  }
}

export async function importCapsule(serialized, cryptoApi = globalThis.crypto) {
  if (typeof serialized !== "string" ||
      new TextEncoder().encode(serialized).byteLength > MAX_CAPSULE_BYTES) {
    return fail("SV-Capsule-0003", "Capsule is malformed or exceeds the 16 MiB import limit.");
  }
  let envelope;
  try {
    envelope = JSON.parse(serialized);
  } catch {
    return fail("SV-Capsule-0004", "Capsule is not valid JSON.");
  }
  const expectedEnvelopeKeys = ["build_code", "integrity", "ledger", "schema", "seed", "version"];
  const envelopeKeys = envelope && typeof envelope === "object" && !Array.isArray(envelope)
    ? Object.keys(envelope).sort()
    : [];
  if (!envelope || typeof envelope !== "object" || Array.isArray(envelope) ||
      envelopeKeys.length !== expectedEnvelopeKeys.length ||
      envelopeKeys.some((key, index) => key !== expectedEnvelopeKeys[index]) ||
      envelope.schema !== CAPSULE_SCHEMA || envelope.version !== CAPSULE_VERSION ||
      envelope.build_code !== RELEASE_CODE ||
      !envelope.integrity || typeof envelope.integrity !== "object" ||
      Array.isArray(envelope.integrity) ||
      Object.keys(envelope.integrity).sort().join(",") !== "algorithm,digest" ||
      envelope.integrity.algorithm !== "SHA-256" ||
      typeof envelope.integrity.digest !== "string" ||
      !/^[0-9A-F]{64}$/.test(envelope.integrity.digest)) {
    return fail("SV-Capsule-0005", "Capsule schema, release code or integrity envelope is unsupported.");
  }
  const payload = {
    schema: envelope.schema,
    version: envelope.version,
    build_code: envelope.build_code,
    seed: envelope.seed,
    ledger: envelope.ledger
  };
  try {
    const expected = await sha256Hex(canonicalJson(payload), cryptoApi);
    if (expected !== envelope.integrity.digest) {
      return fail("SV-Capsule-0006", "Capsule SHA-256 digest mismatch.");
    }
  } catch (error) {
    return fail("SV-Capsule-0007", error.message || "Capsule digest could not be verified.");
  }
  if (envelope.seed !== envelope.ledger?.[1]) {
    return fail("SV-Capsule-0008", "Capsule seed does not match its ledger.");
  }
  const checked = validateLedger(envelope.ledger);
  return checked.ok ? ok(envelope.ledger) : checked;
}
