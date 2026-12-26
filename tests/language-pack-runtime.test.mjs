import test from "node:test";
import assert from "node:assert/strict";
import { readFile } from "node:fs/promises";
import { validateLanguagePack } from "../i18n/language-pack-runtime.v1.js";

const common = JSON.parse(await readFile(new URL("../i18n/catalogs.v1.json", import.meta.url), "utf8"));
const mora = JSON.parse(await readFile(new URL("../i18n/mora.v1.json", import.meta.url), "utf8"));
const sourceCatalogs = {
  common: common.locales.en.messages,
  mora: mora.locales.en.messages
};

function sample(overrides = {}) {
  return {
    schema: "duck.language-pack/v1",
    locale: "fr",
    name: "Français",
    direction: "ltr",
    reviewStatus: "human-reviewed",
    coverage: "partial",
    messages: {
      common: { "common.action.cancel": "Annuler" },
      mora: { "desktop": "Bureau" }
    },
    ...overrides
  };
}

test("accepts a reviewed partial pack with known keys", () => {
  const pack = validateLanguagePack(sample(), sourceCatalogs);
  assert.equal(pack.locale, "fr");
  assert.equal(pack.coverage, "partial");
  assert.equal(pack.messages.common["common.action.cancel"], "Annuler");
});

test("rejects invalid and non-canonical locale tags", () => {
  assert.throws(() => validateLanguagePack(sample({ locale: "fr_FR" }), sourceCatalogs), /not valid BCP-47/);
  assert.throws(() => validateLanguagePack(sample({ locale: "FR" }), sourceCatalogs), /canonical BCP-47/);
});

test("rejects unreviewed packs and empty message payloads", () => {
  assert.throws(() => validateLanguagePack(sample({ reviewStatus: "machine-draft" }), sourceCatalogs), /human-reviewed/);
  assert.throws(() => validateLanguagePack(sample({ messages: { common: {}, mora: {} } }), sourceCatalogs), /no translated messages/);
});

test("rejects unknown keys and replacement characters", () => {
  assert.throws(() => validateLanguagePack(sample({
    messages: { common: { "common.unknown": "x" }, mora: {} }
  }), sourceCatalogs), /Unknown common message id/);
  assert.throws(() => validateLanguagePack(sample({
    messages: { common: { "common.action.cancel": "A\uFFFDnnuler" }, mora: {} }
  }), sourceCatalogs), /Invalid or empty translation/);
});

test("complete only means complete coverage of both bundled catalog surfaces", () => {
  const commonMessages = Object.fromEntries(Object.keys(sourceCatalogs.common).map((key) => [key, "tr:" + key]));
  const moraMessages = Object.fromEntries(Object.keys(sourceCatalogs.mora).map((key) => [key, "tr:" + key]));
  const pack = sample({
    coverage: "complete",
    messages: { common: commonMessages, mora: moraMessages }
  });
  assert.equal(validateLanguagePack(pack, sourceCatalogs).coverage, "complete");
  assert.throws(() => validateLanguagePack(sample({ coverage: "complete" }), sourceCatalogs), /every common and Mora source message/);
});

test("rejects unknown pack properties and message surfaces", () => {
  assert.throws(() => validateLanguagePack(sample({ unexpected: true }), sourceCatalogs), /Unknown language pack property/);
  assert.throws(() => validateLanguagePack(sample({
    messages: { common: { "common.action.cancel": "Annuler" } }
  }), sourceCatalogs), /must contain only the common and mora message surfaces/);
  assert.throws(() => validateLanguagePack(sample({
    messages: { common: {}, mora: {}, native: { "workspace.title": "..." } }
  }), sourceCatalogs), /must contain only the common and mora message surfaces/);
});
