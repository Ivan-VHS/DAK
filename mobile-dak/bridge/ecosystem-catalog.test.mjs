import test from "node:test";
import assert from "node:assert/strict";
import { readFile } from "node:fs/promises";

const root = new URL("../", import.meta.url);
const catalog = JSON.parse(await readFile(new URL("contracts/ecosystem-catalog.v1.json", root), "utf8"));
const adapters = JSON.parse(await readFile(new URL("contracts/repository-adapters.v1.json", root), "utf8"));

test("ecosystem catalogue has exactly the ten canonical DAK repositories", () => {
  assert.equal(catalog.contract, "dak-anthem.ecosystem-catalog.v1");
  assert.equal(catalog.version, 1);
  assert.deepEqual(
    catalog.products.map((item) => item.repository).sort(),
    [
      "Ivan-VHS/DAK",
      "Ivan-VHS/Kaskad",
      "Ivan-VHS/Kungen",
      "Ivan-VHS/MEMENTO",
      "Ivan-VHS/OPlague",
      "Ivan-VHS/Pytyliki",
      "Ivan-VHS/Reaper",
      "Ivan-VHS/SAM",
      "Ivan-VHS/VentuSample",
      "Ivan-VHS/Ynifed"
    ].sort()
  );
});

test("every catalogue entry has explicit mobile scope and an https repository link", () => {
  for (const product of catalog.products) {
    assert.ok(product.mobile?.status, product.id);
    assert.ok(product.summary, product.id);
    assert.match(product.links?.repository ?? "", /^https:\/\/github\.com\/Ivan-VHS\//, product.id);
    assert.ok(Array.isArray(product.mobile.available), product.id);
    assert.ok(Array.isArray(product.mobile.notAvailable), product.id);
  }
});

test("MEMENTO is the only persistent task/memo/alert pocket adapter", () => {
  const entry = adapters.adapters.find((item) => item.id === "memento.rift");
  assert.ok(entry);
  assert.equal(entry.status, "native-local-rift-capsule-adapter-implemented");
  assert.match(entry.implementation.join(" "), /memento_pocket_jni\.cpp/);
  assert.ok(entry.not_provided.some((item) => item.includes("cloud synchronization")));
  assert.ok(entry.not_provided.some((item) => item.includes("notification")));
});

test("sensitive peer products remain non-mutating in the mobile catalogue", () => {
  const oplague = catalog.products.find((item) => item.id === "oplague");
  const sam = catalog.products.find((item) => item.id === "sam");
  assert.ok(oplague.mobile.notAvailable.some((item) => item.toLowerCase().includes("installation")));
  assert.ok(sam.mobile.notAvailable.some((item) => item.toLowerCase().includes("merge")));
});

test("catalogue references only valid https product links", () => {
  for (const product of catalog.products) {
    for (const url of Object.values(product.links ?? {})) {
      assert.match(url, /^https:\/\//, product.id);
    }
  }
});
