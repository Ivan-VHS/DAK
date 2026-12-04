import test from "node:test";
import assert from "node:assert/strict";
import { readFile } from "node:fs/promises";
import vm from "node:vm";
const source = await readFile(new URL("./anthem-host.js", import.meta.url), "utf8");
function boot(extra = {}) { const context = { TextEncoder, setTimeout, clearTimeout, ...extra }; vm.runInNewContext(source, context); return context; }
function host(capabilities, invoke, sessionEpoch = 7) { return { DAKAnthemHost: { version: "test-host", sessionEpoch, capabilities, invoke } }; }
test("preview state is explicit and telemetry is not fabricated", () => { const c=boot(); assert.equal(c.DAKAnthemBridge.state().connected,false); assert.equal(c.DAKAnthemBridge.state().mode,"browser-preview"); });
test("unknown capability denied before host call", async () => { const c=boot(host(["*"],()=>{throw Error("must not run")})); await assert.rejects(c.DAKAnthemBridge.invoke("process.shell.exec",{}),/CAPABILITY_NOT_IN_CONTRACT/); });
test("capability requires explicit grant", async () => { const c=boot(host([],()=>({ok:true}))); await assert.rejects(c.DAKAnthemBridge.invoke("system.identity.read",{}),/CAPABILITY_NOT_GRANTED/); });
test("args must be bounded objects", async () => { const c=boot(host(["system.identity.read"],r=>({ok:true,requestId:r.requestId,sessionEpoch:r.sessionEpoch}))); await assert.rejects(c.DAKAnthemBridge.invoke("system.identity.read",[]),/ARGS_MUST_BE_OBJECT/); await assert.rejects(c.DAKAnthemBridge.invoke("system.identity.read",{v:"x".repeat(17000)}),/ARGS_TOO_LARGE/); });
test("malformed response rejected", async () => { const c=boot(host(["system.identity.read"],()=>"success")); await assert.rejects(c.DAKAnthemBridge.invoke("system.identity.read",{}),/INVALID_HOST_RESPONSE/); });
test("valid correlated response accepted", async () => { const c=boot(host(["system.identity.read"],r=>({ok:true,requestId:r.requestId,sessionEpoch:r.sessionEpoch,data:{value:42}}))); const out=await c.DAKAnthemBridge.invoke("system.identity.read",{}); assert.equal(out.data.value,42); });
test("mismatched request id rejected", async () => { const c=boot(host(["system.identity.read"],()=>({ok:true,requestId:"stale",sessionEpoch:7}))); await assert.rejects(c.DAKAnthemBridge.invoke("system.identity.read",{}),/HOST_RESPONSE_ID_MISMATCH/); });
test("stale session epoch rejected", async () => { const c=boot(host(["system.identity.read"],r=>({ok:true,requestId:r.requestId,sessionEpoch:r.sessionEpoch+1}))); await assert.rejects(c.DAKAnthemBridge.invoke("system.identity.read",{}),/HOST_SESSION_EPOCH_MISMATCH/); });
test("oversized host response rejected", async () => { const c=boot(host(["system.identity.read"],r=>({ok:true,requestId:r.requestId,sessionEpoch:r.sessionEpoch,data:"x".repeat(17000)}))); await assert.rejects(c.DAKAnthemBridge.invoke("system.identity.read",{}),/HOST_RESPONSE_TOO_LARGE/); });
