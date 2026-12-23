import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import test from "node:test";

const read = (path) => readFileSync(new URL(path, import.meta.url), "utf8");
const ports = JSON.parse(read("./supported-devices.v1.json"));
const host = JSON.parse(read("./contracts/installer-host.v1.json"));
const manifest = JSON.parse(read("./manifest.webmanifest"));
const html = read("./index.html");
const app = read("./app.js");
const nativeUi = read("../android/app/src/main/java/org/ivanvhs/dakanthem/AnthemInstallerCenter.kt");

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

test("standalone launcher includes both DAK systems and the fallback choices", () => {
  assert.equal(manifest.name, "DAK ANTHEM Install Center");
  assert.equal(manifest.display, "standalone");
  for (const page of ["overview", "device", "systems", "recovery"]) {
    assert.match(html, new RegExp('data-page-view="' + page + '"'));
  }
  for (const field of ["manufacturer", "model", "codename", "soc", "firmware"]) {
    assert.match(html, new RegExp('id="' + field + '"'));
  }
  for (const os of ["dak", "anthem", "android", "recovery"]) {
    assert.match(html, new RegExp('data-os="' + os + '"'));
  }
  assert.match(html, /DAK ANTHEM/);
  assert.match(html, /data-go="systems"/);
});

test("browser installer is permanently fail-closed", () => {
  assert.match(app, /const canWrite = false/);
  assert.match(app, /\$\("#install-button"\)\.disabled = !canWrite/);
  assert.match(app, /DAKAnthemInstallerHost/);
  assert.doesNotMatch(app, /fastboot|flashall|reboot-bootloader/i);
});

test("native mobile selector presents both systems without writing firmware", () => {
  assert.match(nativeUi, /title = "DAK"/);
  assert.match(nativeUi, /title = "DAK ANTHEM"/);
  assert.match(nativeUi, /NATIVE BOOT MANAGER OFFLINE/);
  assert.doesNotMatch(nativeUi, /fastboot|flashall|reboot-bootloader/i);
});
