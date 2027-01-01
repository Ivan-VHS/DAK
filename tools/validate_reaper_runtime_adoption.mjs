import { readFileSync, existsSync } from "node:fs";
import { resolve } from "node:path";
import { fileURLToPath } from "node:url";
const root=resolve(fileURLToPath(new URL("..",import.meta.url)));
const c=JSON.parse(readFileSync(resolve(root,"reaper-runtime.adoption.v1.json"),"utf8"));
const expected={".ptl":"pytyliki",".opl":"opl",".ka":"reaper",".gdr":"godra",".most":"reaper"};
const errors=[]; const fail=(m)=>errors.push(m);
if(c.schema!=="ivhs.reaper.runtime-consumer.v1")fail("bad contract schema");
if(c.runtime_authority?.name!=="Reaper"||c.runtime_authority?.mandatory!==true||c.runtime_authority?.fallback!=="forbidden")fail("Reaper must be mandatory with no fallback");
if(!c.project_role?.id||!c.project_role?.responsibility)fail("DAK runtime ownership role missing");
for(const [ext,adapter] of Object.entries(expected)){const r=c.format_routes?.[ext];if(!r||r.adapter!==adapter||!r.purpose||!r.execution_boundary)fail(`invalid route ${ext}`);}
if(Object.keys(c.format_routes??{}).sort().join("|")!==Object.keys(expected).sort().join("|"))fail("format routes do not match required set");
if(c.host_boundary?.no_reaper_in_early_boot_or_irq_without_abi!==true)fail("native boot/IRQ boundary must stay explicit");
const mf=["polyglot.fabric.json","POLYGLOT_FABRIC.json"].find(n=>existsSync(resolve(root,n)));
if(mf){const m=JSON.parse(readFileSync(resolve(root,mf),"utf8"));if(m.runtime_authority?.authority!=="Reaper"||m.runtime_authority?.mandatory!==true)fail("Fabric does not require Reaper");for(const [ext,a] of Object.entries(expected)){if(m.discovery?.extensions?.[ext]!==a)fail(`Fabric route mismatch ${ext}`);if(!Array.isArray(m.runtimes?.[a]?.command))fail(`missing runtime argv ${ext}`);}}
if(errors.length){for(const e of errors)process.stderr.write(`REAPER-DAK-E001: ${e}\n`);process.exitCode=1;}else process.stdout.write("DAK Reaper runtime contract verified: five routes; native boot/IRQ boundary preserved.\n");
