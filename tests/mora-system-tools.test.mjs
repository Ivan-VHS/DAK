import test from "node:test";
import assert from "node:assert/strict";
import {readFileSync,existsSync} from "node:fs";
import {fileURLToPath} from "node:url";
import path from "node:path";
import {summarizeDuckSystemTools,filterDuckSystemTools,duckSystemToolEvidence,duckSystemToolMaturityLabel} from "../mora/system-tools.js";
const root=path.resolve(path.dirname(fileURLToPath(import.meta.url)),"..");
const catalog=JSON.parse(readFileSync(path.join(root,"catalogs/duck-system-programs-563.v1.json"),"utf8"));
const evidence=JSON.parse(readFileSync(path.join(root,"catalogs/duck-system-tools-native-evidence.v1.json"),"utf8"));
const index=readFileSync(path.join(root,"mora/index.html"),"utf8"),app=readFileSync(path.join(root,"mora/app.js"),"utf8");
test("the policy catalogue has 563 unique stable IDs",()=>{
 assert.equal(catalog.count,563);assert.equal(catalog.programs.length,563);assert.equal(new Set(catalog.programs.map(x=>x.id)).size,563);
});
test("Mora never reports Reaper policy entries as live DABI64 tools",()=>{
 const s=summarizeDuckSystemTools(catalog,evidence);assert.equal(s.total,563);assert.equal(s.liveToolCount,0);assert.equal(s.policyOnlyCount,563);assert.equal(evidence.dispatcher.state,"not-connected");
});
test("native evidence refers only to existing catalogue IDs and repository files",()=>{
 const ids=new Set(catalog.programs.map(x=>x.id)),seen=new Set();
 for(const p of evidence.providers){
  assert.ok(p.id&&p.title&&p.catalog_ids.length);
  for(const id of p.catalog_ids){assert.ok(ids.has(id));assert.ok(!seen.has(id));seen.add(id);}
  for(const file of [...p.sources,...p.tests])assert.ok(existsSync(path.join(root,file)),"missing evidence: "+file);
 }
});
test("Mora filters the complete list by domain and query",()=>{
 assert.equal(filterDuckSystemTools(catalog.programs,{domain:"memory"}).length,28);
 const found=filterDuckSystemTools(catalog.programs,{query:"DKSYS-0215"});assert.equal(found.length,1);assert.equal(found[0].name,"network-firewall-rules-inspect");
 assert.equal(filterDuckSystemTools(catalog.programs,{query:"not-a-tool"}).length,0);
});
test("provider evidence does not imply execution readiness",()=>{
 const p=duckSystemToolEvidence(evidence,"DKSYS-0081");assert.equal(p.id,"memory.frame-allocator");assert.equal(p.maturity,"ctest-target-configured");
 assert.match(duckSystemToolMaturityLabel(p.maturity),/CTest/);assert.equal(duckSystemToolEvidence(evidence,"DKSYS-0563"),null);
});
test("the registry is directly openable from Mora",()=>{
 assert.match(index,/data-app="system-tools"/);assert.match(app,/case "system-tools"/);assert.match(app,/initializeSystemToolsPanel/);
});
