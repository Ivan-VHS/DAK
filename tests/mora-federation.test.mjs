import test from "node:test";
import assert from "node:assert/strict";
import { readFile } from "node:fs/promises";

const root = new URL("../", import.meta.url);
const html = await readFile(new URL("mora/index.html", root), "utf8");
const app = await readFile(new URL("mora/app.js", root), "utf8");
const serviceWorker = await readFile(new URL("mora/service-worker.js", root), "utf8");
const registry = JSON.parse(await readFile(new URL("federation/mora-workbenches.v1.json", root), "utf8"));
const federation = JSON.parse(await readFile(new URL("federation/repositories.v1.json", root), "utf8"));
const release = JSON.parse(await readFile(new URL("federation/release-edition.v1.json", root), "utf8"));
const appRegistry = JSON.parse(await readFile(new URL("mora/apps.json", root), "utf8"));
const nativeLauncher = await readFile(new URL("mora/native/main.cpp", root), "utf8");

const ids = ["reaper-workbench", "pytyliki-workbench", "oplague-workbench", "ventusample-workbench"];
const repoIds = ["pytyliki", "reaper", "oplague", "ventusample"];

test("Mora launcher exposes every pinned ecosystem workbench", () => {
  assert.equal(registry.schema, "duckos.mora-workbenches.v1");
  assert.equal(registry.policy.browser_launch, "panel-only");
  assert.equal(registry.policy.external_process_launch, false);
  assert.equal(registry.policy.auto_execute, false);
  assert.deepEqual(registry.workbenches.map((entry) => entry.id), ids);
  assert.equal(appRegistry.schema_version, "1.4.0");
  assert.deepEqual(appRegistry.ecosystem_workbenches.map((entry) => entry.id), [...ids, "kaskad-k3-workbench"]);
  assert.ok(appRegistry.ecosystem_workbenches.every((entry) => entry.auto_execute === false));
  for (const entry of registry.workbenches) {
    assert.ok(html.includes('data-app="' + entry.id + '"'), entry.id + " has no desktop launcher");
    assert.ok(app.includes('"' + entry.id + '": { name:'), entry.id + " has no Mora app definition");
    assert.ok(app.includes('case "' + entry.id + '":'), entry.id + " has no panel route");
    assert.ok(app.includes(entry.documentation.replace("projects/", "../projects/")), entry.id + " has no local documentation route");
    assert.ok(entry.path.startsWith("projects/"));
    assert.ok(entry.license);
    assert.ok(entry.build && entry.test);
  }
});

test("Kaskad K3 is a native confirmed Mora calculator backed by the pinned CLI", () => {
  const k3 = appRegistry.ecosystem_workbenches.find((entry) => entry.id === "kaskad-k3-workbench");
  assert.ok(k3, "Kaskad K3 must be present in the native application catalogue");
  assert.equal(k3.project, "pytyliki");
  assert.equal(k3.executable, "release/bin/pytyliki-k3");
  assert.equal(k3.interface, "pytyliki.k3.result.v1");
  assert.equal(k3.license, "Apache-2.0");
  assert.ok(k3.runtime_boundary.includes("signed-int64"));
  assert.equal(k3.external_launch, "native_allowlisted_user_confirmed");
  assert.equal(k3.auto_execute, false);
  assert.equal(k3.panel, "mora/app.js#kaskad-k3-workbench");
  assert.ok(app.includes('"kaskad-k3-workbench": { name:'));
  assert.ok(app.includes('case "kaskad-k3-workbench":'));
  assert.equal(appRegistry.integration.external_launch, "native_allowlisted_user_confirmed");
  assert.ok(html.includes('data-app="kaskad-k3-workbench"'));
  assert.ok(appRegistry.integration.execution_rule.includes("without a shell"));
  assert.ok(nativeLauncher.includes('"kaskad-k3-workbench"'));
  assert.ok(nativeLauncher.includes("pytyliki.k3.result.v1"));
  assert.ok(nativeLauncher.includes("process.setArguments(arguments)"));
  assert.ok(nativeLauncher.includes("waitForFinished(3000)"));
  assert.ok(release.desktop.native_host_launcher === "qt-hard-coded-allowlist");
  assert.equal(release.desktop.native_host_launch_requires_user_confirmation, true);
  assert.equal(release.desktop.native_host_launch_auto_execute, false);
});

test("federation pins exactly the four active user-space repositories", () => {
  assert.deepEqual(federation.repositories.map((entry) => entry.id), repoIds);
  assert.deepEqual(registry.workbenches.map((entry) => entry.project), ["reaper", "pytyliki", "oplague", "ventusample"]);
  assert.ok(federation.repositories.every((entry) => entry.auto_execute === false));
  assert.ok(federation.repositories.every((entry) => /^[0-9a-f]{40}$/.test(entry.pinned_commit)));
  assert.ok(federation.repositories.every((entry) => entry.path.startsWith("projects/")));
  for (const project of release.projects) {
    const pinned = federation.repositories.find((entry) => entry.id === project.id);
    assert.ok(pinned, project.id + " is missing from the federation contract");
    assert.equal(project.commit, pinned.pinned_commit, project.id + " release pin must match its gitlink contract");
  }
});

test("release metadata declares firmware and application boundaries honestly", () => {
  assert.equal(release.schema, "duckos.release-edition.v1");
  assert.equal(release.boot.kernel_stage, 1);
  assert.equal(release.boot.desktop_session_from_kernel, false);
  assert.equal(release.desktop.external_process_launch, false);
  assert.equal(release.projects.length, 4);
  assert.equal(release.release_policy.artificial_size_padding, false);
  assert.ok(serviceWorker.includes("mora-shell-v10-k3-workbench"));
});
