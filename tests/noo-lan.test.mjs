import test from "node:test";
import assert from "node:assert/strict";
import { readFile } from "node:fs/promises";

import {
  NOO_LAN_PROFILE_SCHEMA,
  normalizeNooLanProfile,
  decidePwaRequest
} from "../ecosystem/mora/noo-lan-policy.js";

const root = new URL("../", import.meta.url);
const profile = JSON.parse(await readFile(new URL("contracts/noo-lan-profile.v1.json", root), "utf8"));
const schema = JSON.parse(await readFile(new URL("schemas/noo-lan-profile.v1.schema.json", root), "utf8"));
const serviceWorker = await readFile(new URL("ecosystem/mora/service-worker.js", root), "utf8");
const desktopHtml = await readFile(new URL("ecosystem/mora/index.html", root), "utf8");

test("the checked-in NOO LAN profile is offline-first and defaults to no network cut", () => {
  assert.equal(profile.schema, NOO_LAN_PROFILE_SCHEMA);
  assert.equal(profile.version, 1);
  assert.equal(profile.enabled, false);
  assert.equal(profile.mode, "noo_lan");
  assert.deepEqual(Object.values(profile.wan).filter((value) => value === "deny").length, 2);
  assert.equal(profile.wan.dns, "deny_external");
  assert.equal(profile.wan.doh, "deny_external");
  assert.equal(profile.wan.dot, "deny_external");
  assert.equal(profile.wan.quic, "deny_external");
  assert.equal(profile.lan.enabled, false);
  assert.equal(profile.lan.discovery, "disabled");
  assert.equal(profile.cloud.fallback, false);
  assert.equal(profile.cloud.telemetry, false);
  assert.equal(profile.cloud.outbox.encrypted, true);
});

test("the profile schema rejects permissive defaults by construction", () => {
  assert.equal(schema.properties.mode.enum.includes("noo_lan_mesh"), true);
  assert.equal(schema.properties.wan.properties.ipv4.const, "deny");
  assert.equal(schema.properties.wan.properties.ipv6.const, "deny");
  assert.equal(schema.properties.cloud.properties.fallback.const, false);
  assert.equal(schema.properties.security.properties.default_deny.const, true);
  assert.equal(schema.allOf.length, 3);
});

test("normalization accepts only an explicit boolean enable", () => {
  assert.equal(normalizeNooLanProfile({ enabled: true }).enabled, true);
  for (const value of [undefined, null, {}, { enabled: "true" }, { enabled: 1 }]) {
    assert.equal(normalizeNooLanProfile(value).enabled, false);
  }
});

const profileOn = normalizeNooLanProfile({ enabled: true });
const profileOff = normalizeNooLanProfile({ enabled: false });
const origin = "https://dak.local";
const scope = "/mora/";

test("NOO LAN PWA guard serves cached same-origin reads only", () => {
  assert.deepEqual(
    decidePwaRequest(profileOn, {
      method: "GET",
      url: "https://dak.local/mora/styles.css",
      mode: "no-cors"
    }, origin, scope, true),
    { action: "cache", reason: "cached-local-response" }
  );
});

test("NOO LAN PWA guard falls back to the cached shell for an uncached in-scope navigation", () => {
  assert.deepEqual(
    decidePwaRequest(profileOn, {
      method: "GET",
      url: "https://dak.local/mora/settings",
      mode: "navigate"
    }, origin, scope, false),
    { action: "fallback", reason: "cached-shell-navigation" }
  );
});

test("NOO LAN PWA guard blocks external origins, non-GET requests and out-of-scope routes", () => {
  assert.equal(decidePwaRequest(profileOn, {
    method: "GET", url: "https://example.com/api", mode: "cors"
  }, origin, scope, false).reason, "external-origin");

  assert.equal(decidePwaRequest(profileOn, {
    method: "POST", url: "https://dak.local/mora/api", mode: "cors"
  }, origin, scope, false).reason, "non-read-request");

  assert.equal(decidePwaRequest(profileOn, {
    method: "GET", url: "https://dak.local/private", mode: "cors"
  }, origin, scope, false).reason, "outside-shell-scope");
});

test("disabled PWA profile delegates to ordinary browser networking", () => {
  assert.deepEqual(
    decidePwaRequest(profileOff, {
      method: "GET",
      url: "https://example.com/",
      mode: "cors"
    }, origin, scope, false),
    { action: "network", reason: "profile-disabled" }
  );
});

test("MORA exposes the shell-only guard and registers the NOO LAN controller", () => {
  assert.ok(desktopHtml.includes('id="noo-lan-toggle"'));
  assert.ok(desktopHtml.includes('src="noo-lan.js"'));
  assert.ok(serviceWorker.includes("DAK_NOO_LAN_SET_V1"));
  assert.ok(serviceWorker.includes("mora-pwa-only"));
  assert.ok(serviceWorker.includes("mora-shell-v12-noo-lan"));
  assert.ok(serviceWorker.includes("decidePwaRequest"));
});
