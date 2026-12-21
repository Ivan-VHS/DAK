import test from "node:test";
import assert from "node:assert/strict";

import {
  MORA_V3_APP_DEFINITIONS,
  moraV3PanelMarkup
} from "../ecosystem/mora/mora-v3-system-apps.js";

test("Mora v3 first-party system apps are registered", () => {
  const expected = [
    "dak-store",
    "reaper-terminal",
    "workspaces",
    "expedition",
    "system-monitor",
    "vhs-planet",
    "dak-cloud",
    "dak-settings"
  ];
  for (const id of expected) {
    assert.ok(Object.hasOwn(MORA_V3_APP_DEFINITIONS, id), "missing app definition: " + id);
  }
});

test("Mora v3 app panels expose their intended controls", () => {
  assert.match(moraV3PanelMarkup("dak-store"), /data-store-search/);
  assert.match(moraV3PanelMarkup("reaper-terminal"), /data-terminal-form/);
  assert.match(moraV3PanelMarkup("workspaces"), /data-workspace-select/);
  assert.match(moraV3PanelMarkup("expedition"), /webkitdirectory/);
  assert.match(moraV3PanelMarkup("system-monitor"), /data-monitor-threads/);
  assert.match(moraV3PanelMarkup("kavun"), /data-gallery-files/);
  assert.match(moraV3PanelMarkup("vhs-planet"), /data-vhs-audio/);
  assert.match(moraV3PanelMarkup("dak-cloud"), /data-cloud-export/);
  assert.match(moraV3PanelMarkup("dak-settings"), /data-settings-scale/);
});

test("the browser terminal advertises only bounded built-in commands", () => {
  const panel = moraV3PanelMarkup("reaper-terminal");
  for (const command of ["help", "version", "apps", "status", "date", "clear"]) {
    assert.ok(panel.includes(command), "missing terminal command " + command);
  }
  assert.match(panel, /произвольное выполнение команд отключено/i);
});

test("cloud backup UI is explicit about local-only storage", () => {
  const panel = moraV3PanelMarkup("dak-cloud");
  assert.match(panel, /локальный профиль/i);
  assert.match(panel, /удалённая синхронизация пока не подключены/i);
});

test("unrecognized app ids do not produce an accidental v3 panel", () => {
  assert.equal(moraV3PanelMarkup("not-a-real-app"), "");
});
