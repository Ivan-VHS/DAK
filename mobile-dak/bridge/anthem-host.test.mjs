import test from "node:test";import assert from "node:assert/strict";import{readFile}from"node:fs/promises";import vm from"node:vm";
const src=await readFile(new URL("./anthem-host.js",import.meta.url),"utf8");
function boot(extra={}){const c={TextEncoder,...extra};vm.runInNewContext(src,c);return c}
test("preview host is unavailable, not faked",()=>{const c=boot();assert.equal(c.DAKAnthemBridge.state().connected,false);assert.equal(c.DAKAnthemBridge.state().mode,"browser-preview")});
test("unknown capability denied",async()=>{const c=boot({DAKAnthemHost:{capabilities:["*"],invoke:()=>{throw Error("called")}}});await assert.rejects(c.DAKAnthemBridge.invoke("process.shell.exec",{}),/CAPABILITY_NOT_IN_CONTRACT/)});
test("ungranted capability denied",async()=>{const c=boot({DAKAnthemHost:{capabilities:[],invoke:()=>({ok:true})}});await assert.rejects(c.DAKAnthemBridge.invoke("system.identity.read",{}),/CAPABILITY_NOT_GRANTED/)});
test("argument must be object",async()=>{const c=boot({DAKAnthemHost:{capabilities:["system.identity.read"],invoke:()=>({ok:true})}});await assert.rejects(c.DAKAnthemBridge.invoke("system.identity.read",[]),/ARGS_MUST_BE_OBJECT/)});
test("invalid host reply rejected",async()=>{const c=boot({DAKAnthemHost:{capabilities:["system.identity.read"],invoke:()=>"ok"}});await assert.rejects(c.DAKAnthemBridge.invoke("system.identity.read",{}),/INVALID_HOST_RESPONSE/)});
