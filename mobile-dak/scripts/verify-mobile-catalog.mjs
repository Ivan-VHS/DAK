import { readFile, writeFile } from "node:fs/promises";
import { dirname, resolve } from "node:path";
import { fileURLToPath } from "node:url";
const root=resolve(dirname(fileURLToPath(import.meta.url)),"../..");
const json=async p=>JSON.parse(await readFile(resolve(root,p),"utf8"));
const [mora,adapters,catalog]=await Promise.all([
 json("mora/apps.json"),json("mobile-dak/contracts/repository-adapters.v1.json"),json("mobile-dak/catalog/mobile-app-catalog.v1.json")
]);
const expected=new Set(mora.built_in_apps.map(a=>a.id)),actual=new Set(catalog.builtInApps.map(a=>a.id));
const adapterIds=new Set(adapters.adapters.map(a=>a.id));
const missingApps=[...expected].filter(id=>!actual.has(id));
const missingAdapters=catalog.repositoryWorkbenches.flatMap(a=>a.adapterIds).filter(id=>!adapterIds.has(id));
const duplicateApps=catalog.builtInApps.map(a=>a.id).filter((id,i,all)=>all.indexOf(id)!==i);
if(catalog.contract!=="dak-anthem.mobile-catalog.v1"||missingApps.length||missingAdapters.length||duplicateApps.length)throw Error(JSON.stringify({missingApps,missingAdapters,duplicateApps}));
for(const id of ["cockos","olaab"])if(catalog.builtInApps.find(a=>a.id===id)?.mobileStatus!=="policy-limited")throw Error(id+" must remain audio/DSP restricted");
if(!catalog.repositoryWorkbenches.some(a=>a.id==="repo-ventusample"&&a.mobileStatus==="native-limited"))throw Error("VentuSample owner missing");
const source=await readFile(resolve(root,"mobile-dak/catalog/mobile-app-catalog.v1.json"),"utf8");
const target=resolve(root,"mobile-dak/android/app/src/main/assets/mobile-app-catalog.v1.json");
if(process.argv.includes("--write"))await writeFile(target,source,"utf8");
else if(await readFile(target,"utf8")!==source)throw Error("Android catalogue stale; run catalog:sync");
console.log("DAK ANTHEM catalogue OK: "+expected.size+" Mora apps, "+catalog.repositoryWorkbenches.length+" peer repositories, "+adapters.adapters.length+" adapters.");
