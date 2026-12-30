import test from "node:test";
import assert from "node:assert/strict";
import { readFile } from "node:fs/promises";
import {
  STORAGE_KEY,
  POLICY_DEFINITIONS,
  createDefaultState,
  normalizeState,
  createRequest,
  resolveRequest,
  updatePolicy
} from "../desktop/agent-trust-center.mjs";

const root = new URL("../", import.meta.url);
const read = (path) => readFile(new URL(path, root), "utf8");

test("Agent Trust Center starts with least-privilege preview policies", () => {
  const state = createDefaultState();
  assert.equal(state.schema, STORAGE_KEY);
  assert.equal(state.policies["workspace.read"], "ask");
  assert.equal(state.policies["network.connect"], "ask");
  assert.equal(state.policies["process.launch"], "deny");
  assert.equal(state.policies["system.write"], "deny");
  assert.equal(POLICY_DEFINITIONS.length, 4);
});

test("normalization fails closed when stored policy data is malformed", () => {
  const state = normalizeState({
    schema: STORAGE_KEY,
    policies: {
      "workspace.read": "allow",
      "network.connect": "allow",
      "process.launch": "allow",
      "system.write": "allow"
    },
    requests: [{ id: "bad", title: "Bad", capability: "unknown", status: "pending" }],
    events: []
  });
  assert.equal(state.policies["workspace.read"], "allow");
  assert.equal(state.policies["network.connect"], "ask");
  assert.equal(state.policies["process.launch"], "deny");
  assert.equal(state.policies["system.write"], "deny");
  assert.equal(state.requests.length, 0);
});

test("a request is bounded, scoped and recorded as pending", () => {
  const state = createRequest(createDefaultState(), {
    title: "Read selected manifest",
    capability: "workspace.read",
    scope: "Selected folder",
    reason: "Inspect package metadata"
  }, { id: "request-1", at: "2026-12-27T00:00:00.000Z" });

  assert.equal(state.requests.length, 1);
  assert.equal(state.requests[0].id, "request-1");
  assert.equal(state.requests[0].status, "pending");
  assert.equal(state.events[0].kind, "request.created");
  assert.throws(() => createRequest(state, {
    title: "x",
    capability: "workspace.read",
    scope: "Folder"
  }), /не менее 3/);
  assert.throws(() => createRequest(state, {
    title: "Launch unknown",
    capability: "unknown",
    scope: "Folder"
  }), /Неизвестная категория/);
});

test("a denied capability cannot be approved in the preview", () => {
  const pending = createRequest(createDefaultState(), {
    title: "Launch an external process",
    capability: "process.launch",
    scope: "Local preview"
  }, { id: "process-request", at: "2026-12-27T00:00:00.000Z" });

  assert.throws(
    () => resolveRequest(pending, "process-request", "approve"),
    /запрещает/
  );
  const denied = resolveRequest(pending, "process-request", "deny", "2026-12-27T00:01:00.000Z");
  assert.equal(denied.requests[0].status, "denied_preview");
  assert.equal(denied.events.at(-1).kind, "request.denied");
});

test("a human decision records approval without executing the requested action", () => {
  const pending = createRequest(createDefaultState(), {
    title: "Read selected manifest",
    capability: "workspace.read",
    scope: "Selected folder"
  }, { id: "read-request", at: "2026-12-27T00:00:00.000Z" });

  const reviewed = resolveRequest(pending, "read-request", "approve", "2026-12-27T00:02:00.000Z");
  assert.equal(reviewed.requests[0].status, "approved_preview");
  assert.match(reviewed.events.at(-1).detail, /исполнение не запускалось/);
  assert.throws(() => resolveRequest(reviewed, "read-request", "approve"), /уже рассмотрен/);
});

test("policy edits accept only the values declared for each capability", () => {
  const state = updatePolicy(createDefaultState(), "workspace.read", "allow", "2026-12-27T00:00:00.000Z");
  assert.equal(state.policies["workspace.read"], "allow");
  assert.throws(() => updatePolicy(state, "system.write", "allow"), /Недопустимое значение/);
  assert.throws(() => updatePolicy(state, "network.connect", "allow"), /Недопустимое значение/);
});

test("Mora opens the panel through the existing app shell and styles its preview boundary", async () => {
  const [html, app, css, moduleSource] = await Promise.all([
    read("desktop/index.html"),
    read("desktop/app.js"),
    read("desktop/agent-trust-center.css"),
    read("desktop/agent-trust-center.mjs")
  ]);
  assert.match(html, /data-app="Agent Trust Center"/);
  assert.match(html, /agent-trust-center\.css/);
  assert.match(app, /AgentTrustCenter\.mount/);
  assert.match(app, /agent-trust-center-open/);
  assert.match(css, /agent-trust-center-open/);
  assert.match(moduleSource, /NO NATIVE EXECUTION/i);
  assert.match(moduleSource, /CAPABILITY BROKER REMAINS AUTHORITATIVE/i);
});

test("the preview module contains no network or process execution adapter", async () => {
  const source = await read("desktop/agent-trust-center.mjs");
  assert.doesNotMatch(source, /\bfetch\s*\(/);
  assert.doesNotMatch(source, /\bWebSocket\b|\bWorker\b/);
  assert.doesNotMatch(source, /\bchild_process\b|\bspawn\s*\(|\bexec\s*\(/);
  assert.match(source, /localStorage/);
  assert.match(source, /Capability Broker/);
});
