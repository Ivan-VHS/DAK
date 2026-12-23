import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import test from "node:test";

const read = (path) => readFileSync(new URL(path, import.meta.url), "utf8");
const ports = JSON.parse(read("./supported-devices.v1.json"));
const host = JSON.parse(read("./contracts/installer-host.v1.json"));
const manifest = JSON.parse(read("./manifest.webmanifest"));
const html = read("./index.html");
const app = read("./app.js");

test("device-port catalogue fails closed until qualified hardware exists", () => {
  assert.equal(ports.contract, "dak-anthem.device-ports.v1");
  assert.equal(ports.status, "no_verified_device_ports");
  assert.deepEqual(ports.supportedDevices, []);
  assert.equal(ports.policy.requireSignedBootAndSystemImages, true);
  assert.equal(ports.policy.requireVerifiedRestorePath, true);
  assert.equal(ports.policy.requirePhysicalDeviceEvidence, true);
});

test("native host contract separates read, verification and destructive capabilities", () => {
  assert.equal(host.contract, "dak-anthem.installer-host.v1");
  assert.ok(host.readMethods.includes("listDevices"));
  assert.ok(host.capabilities["install.write"]);
  assert.equal(host.rules.unknown_capabilities_are_denied, true);
  assert.equal(host.rules.device_identity_must_be_reread_before_write, true);
  assert.equal(host.rules.no_write_before_explicit_consent, true);
  assert.equal(host.rules.no_generic_fastboot_or_adb_shell, true);
});

test("standalone manifest and all visible setup screens are present", () => {
  assert.equal(manifest.name, "DAK ANTHEM Install Center");
  assert.equal(manifest.display, "standalone");
  for (const page of ["overview", "device", "systems", "recovery"]) {
    assert.match(html, new RegExp('data-page-view="' + page + '"'));
  }
  for (const field of ["manufacturer", "model", "codename", "soc", "firmware"]) {
    assert.match(html, new RegExp('id="' + field + '"'));
  }
  for (const os of ["dak", "android", "recovery"]) {
    assert.match(html, new RegExp('data-os="' + os + '"'));
  }
});

test("installer UI never enables writes without a future native implementation", () => {
  assert.match(app, /const canWrite = false/);
  assert.ok(app.includes('$("#install-button").disabled = true'));
  assert.match(app, /DAKAnthemInstallerHost/);
  assert.doesNotMatch(app, /fastboot|flashall|reboot-bootloader/i);
});
