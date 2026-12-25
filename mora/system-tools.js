export function summarizeDuckSystemTools(catalog,evidence){
 const programs=Array.isArray(catalog?.programs)?catalog.programs:[];
 const registered=new Set(evidence?.dispatcher?.registered_tool_ids??[]);
 const ids=new Set(programs.map(x=>x.id));
 const liveToolCount=[...registered].filter(id=>ids.has(id)).length;
 const providers=Array.isArray(evidence?.providers)?evidence.providers:[];
 return {total:programs.length,liveToolCount,policyOnlyCount:Math.max(0,programs.length-liveToolCount),providerEvidenceCount:providers.length};
}
export function filterDuckSystemTools(programs,options={}){
 const query=String(options.query??"").trim().toLocaleLowerCase("ru-RU"),domain=String(options.domain??"all");
 return (Array.isArray(programs)?programs:[]).filter(p=>{
  if(domain!=="all"&&p.domain!==domain)return false;
  if(!query)return true;
  return [p.id,p.name,p.domain,p.object,p.action,p.capability,p.summary].filter(Boolean).join(" ").toLocaleLowerCase("ru-RU").includes(query);
 });
}
export function duckSystemToolEvidence(evidence,toolId){
 return (Array.isArray(evidence?.providers)?evidence.providers:[]).find(p=>Array.isArray(p.catalog_ids)&&p.catalog_ids.includes(toolId))??null;
}
export function duckSystemToolMaturityLabel(maturity){
 const labels={"policy-catalogued":"Только Reaper-каталог","source-test-unwired":"Исходник + тест, CI не подключён","ctest-target-configured":"C11 / CTest target настроен","native-workflow-test-configured":"Native CI test настроен","kernel-linked":"Связан с образом ядра","qemu-qualified":"Проверен в QEMU","hardware-qualified":"Проверен на оборудовании"};
 return labels[maturity]??"Зрелость не подтверждена";
}
