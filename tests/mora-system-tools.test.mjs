import test from "node:test";
import assert from "node:assert/strict";
import {readFileSync,existsSync} from "node:fs";
import {fileURLToPath} from "node:url";
import path from "node:path";
import {summarizeDuckSystemTools,filterDuckSystemTools,duckSystemToolEvidence,duckSystemToolMaturityLabel} from "../mora/system-tools.js";
const root=path.resolve(path.dirname(fileURLToPath(import.meta.url)),"..");
const catalog=JSON.parse(readFileSync(path.join(root,"catalogs/duck-system-programs-3.v1.json"),"utf8"));
const evidence=JSON.parse(readFileSync(path.join(root,"catalogs/duck-system-tools-native-evidence.v1.json"),"utf8"));
const apps=JSON.parse(readFileSync(path.join(root,"mora/apps.json"),"utf8"));
const index=readFileSync(path.join(root,"mora/index.html"),"utf8"),app=readFileSync(path.join(root,"mora/app.js"),"utf8");
test("the focused catalogue contains exactly three unique stable IDs",()=>{
 assert.equal(catalog.count,3);assert.equal(catalog.programs.length,3);
 assert.deepEqual(catalog.programs.map(x=>x.id),["DKSYS-0018","DKSYS-0083","DKSYS-0215"]);
 assert.equal(new Set(catalog.programs.map(x=>x.id)).size,3);
});
test("Mora does not report policy entries as live DABI64 tools",()=>{
 const s=summarizeDuckSystemTools(catalog,evidence);
 assert.equal(s.total,3);assert.equal(s.liveToolCount,0);assert.equal(s.policyOnlyCount,3);
 assert.equal(s.providerEvidenceCount,3);assert.equal(evidence.dispatcher.state,"not-connected");
});
test("native evidence maps each program to an existing source and test",()=>{
 const ids=new Set(catalog.programs.map(x=>x.id)),seen=new Set();
 for(const p of evidence.providers){
  assert.ok(p.id&&p.title&&p.catalog_ids.length);
  for(const id of p.catalog_ids){assert.ok(ids.has(id));assert.ok(!seen.has(id));seen.add(id);}
  for(const file of [...p.sources,...p.tests])assert.ok(existsSync(path.join(root,file)),"missing evidence: "+file);
 }
 assert.equal(seen.size,3);
});
test("domain and text filters return only the matching program",()=>{
 assert.equal(filterDuckSystemTools(catalog.programs,{domain:"boot"}).length,1);
 assert.equal(filterDuckSystemTools(catalog.programs,{domain:"memory"}).length,1);
 assert.equal(filterDuckSystemTools(catalog.programs,{domain:"network"}).length,1);
 const found=filterDuckSystemTools(catalog.programs,{query:"DKSYS-0215"});
 assert.equal(found.length,1);assert.equal(found[0].name,"network-firewall-rules-verify");
 assert.equal(filterDuckSystemTools(catalog.programs,{query:"not-a-tool"}).length,0);
});
test("provider evidence is separate from execution maturity",()=>{
 const boot=duckSystemToolEvidence(evidence,"DKSYS-0018");
 assert.equal(boot.id,"boot.initramfs-validator");
 assert.equal(duckSystemToolEvidence(evidence,"DKSYS-0563"),null);
 assert.match(duckSystemToolMaturityLabel(boot.maturity),/Native CI/);
});
test("the three-program registry is directly openable in Mora",()=>{
 const systemCenter=apps.built_in_apps.find(x=>x.id==="system-tools");
 assert.ok(systemCenter);
 assert.equal(systemCenter.name,"DAK System Center");
 assert.match(index,/data-app="system-tools"/);
 assert.match(index,/DAK System Center/);
 assert.match(app,/case "system-tools"/);
 assert.match(app,/Десять направлений сведены в одно приложение/);
});
