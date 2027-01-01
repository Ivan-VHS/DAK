import test from "node:test"; import assert from "node:assert/strict"; import {readFileSync} from "node:fs";
const c=JSON.parse(readFileSync(new URL("../reaper-runtime.adoption.v1.json",import.meta.url),"utf8"));
test("Reaper owns policy but not unreviewed boot or interrupt execution",()=>{assert.equal(c.runtime_authority.mandatory,true);assert.equal(c.host_boundary.no_reaper_in_early_boot_or_irq_without_abi,true);});
test("the five required source formats are routed explicitly",()=>{assert.deepEqual(Object.keys(c.format_routes).sort(),[".gdr",".ka",".most",".opl",".ptl"]);});
