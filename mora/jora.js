export const APPLICATION_NAME_POLICY = "independent_product_identity_no_platform_name";

const rows = [
 ["text.editor","Text Editor","Create and edit structured text documents.","content",["text editor","текстовый редактор","текст"]],
 ["audio.editor","Audio Editor","Edit audio, arrange tracks and export local media.","audio",["audio editor","аудиоредактор","звук"]],
 ["translation.workspace","Translator","Translate text and manage language workspaces.","language",["translator","translation","переводчик","перевод"]],
 ["subtitle.editor","Subtitle Editor","Create, time and export subtitle tracks.","media",["subtitle editor","субтитры","субтитр"]],
 ["notes.workspace","Notes","Capture and organize personal notes.","productivity",["notes","заметки","заметка"]],
 ["task.board","Task Board","Track tasks, ownership and progress.","productivity",["task board","kanban","задачи","канбан"]],
 ["calendar.scheduler","Calendar","Plan events and reminders.","productivity",["calendar","календарь"]],
 ["speech.synthesis","Speech Synthesis","Generate speech through a configured provider.","language",["speech synthesis","tts","синтез речи"]],
 ["speech.recognition","Speech Recognition","Transcribe speech with a supported engine.","language",["speech recognition","stt","распознавание речи"]],
 ["code.editor","Code Editor","Edit source files with language-aware tooling.","development",["code editor","редактор кода"]],
 ["spreadsheet.editor","Spreadsheet","Work with structured tables and calculations.","productivity",["spreadsheet","таблицы","электронные таблицы"]],
 ["image.editor","Image Editor","Inspect and edit image assets.","media",["image editor","редактор изображений"]],
 ["video.editor","Video Editor","Assemble and export video timelines.","media",["video editor","видеоредактор"]],
 ["knowledge.graph","Knowledge Graph","Connect entities, references and concepts.","knowledge",["knowledge graph","граф знаний"]],
 ["glossary.manager","Glossary","Maintain terminology and translation memory.","language",["glossary","глоссарий","терминология"]],
 ["presentation.editor","Presentation Editor","Create slide-based presentations.","productivity",["presentation","презентации"]],
 ["debugger","Debugger","Inspect program execution and diagnostic state.","development",["debugger","отладчик"]],
 ["build.pipeline","Build Pipeline","Configure repeatable build and verification steps.","development",["build pipeline","сборка","конвейер сборки"]],
 ["file.manager","File Manager","Organize local files and project assets.","system",["file manager","файловый менеджер","файлы"]],
 ["search.index","Search","Index and retrieve project content.","knowledge",["search","поиск"]],
 ["automation.rules","Automation Rules","Compose explicit, user-approved workflow rules.","automation",["automation","автоматизация"]]
];
export const COMPONENTS = Object.freeze(Object.fromEntries(rows.map(([id,label,description,domain,aliases]) =>
 [id,Object.freeze({id,label,description,domain,aliases:Object.freeze(aliases)})]
)));

const LOCALES = new Set(["en","ru","uk","most"]);
const STYLES = new Set(["compact","balanced","descriptive","formula"]);
const TOPOLOGIES = Object.freeze({
 auto:"Автоматический выбор",
 layered:"Многослойная архитектура",
 pipeline:"Последовательная архитектура",
 hub_spoke:"Общий координатор",
 event_driven:"Событийная архитектура",
 plugin_mesh:"Сеть возможностей",
 hybrid:"Гибридная архитектура"
});
const OBJECTIVES = Object.freeze({
 balanced:"Сбалансированная архитектура",
 low_latency:"Минимальная задержка",
 modularity:"Модульность",
 extensibility:"Расширяемость",
 minimal_complexity:"Минимальная сложность",
 performance:"Производительность",
 reliability:"Надёжность"
});
const EXTRA_TARGETS = new Set(["java","kotlin","python","typescript","rust","c"]);

function unique(values,label) {
 if(new Set(values).size!==values.length) throw new Error("Duplicate "+label+".");
}
function integer(value,min,max,label) {
 const number=Number(value);
 if(!Number.isInteger(number)||number<min||number>max) throw new Error(label+" must be from "+min+" to "+max+".");
 return number;
}
function appName(value) {
 const name=String(value??"").normalize("NFKC").trim().replace(/\s+/gu," ");
 if(!name) return "";
 if(name.length>80) throw new Error("Application name exceeds 80 characters.");
 if(/jora/iu.test(name)) throw new Error("Application name must not contain the platform name Jora.");
 if(!/^[\p{L}\p{N}][\p{L}\p{N}\p{M} _.'’()&+-]*$/u.test(name)) throw new Error("Application name contains unsupported characters.");
 return name;
}
function automaticName(ids,style) {
 const text=ids.includes("text.editor"),audio=ids.includes("audio.editor"),translation=ids.includes("translation.workspace");
 if(ids.length===3&&text&&audio&&translation) {
  if(style==="compact") return "Docs / Audio / Translate";
  if(style==="formula") return "Text + Audio + Language Workspace";
  return "Documents, Media & Languages Workspace";
 }
 if(ids.length===1&&text) return "Documents Workspace";
 if(ids.length===2&&text&&translation) return style==="compact"?"Writing & Language":"Workspace for writing & translation";
 const labels=ids.map(id=>COMPONENTS[id].label).slice(0,3);
 return (labels.join(" & ")+(style==="formula"?" Suite":" Workspace")).slice(0,80).trim();
}
function suggestions(ids,explicitName,style) {
 const triple=ids.length===3&&["text.editor","audio.editor","translation.workspace"].every(id=>ids.includes(id));
 const candidates=triple?["Docs / Audio / Translate Workspace","Documents, Media & Languages Workspace","Workspace for writing, audio editing & translation","Language and Media Workspace"]:[
  automaticName(ids,"compact"),automaticName(ids,"balanced"),automaticName(ids,"descriptive"),automaticName(ids,"formula")
 ];
 const output=[];
 for(const value of [explicitName,...candidates]) {
  const name=String(value??"").trim().slice(0,80);
  if(name&&!/jora/iu.test(name)&&!output.includes(name)) output.push(name);
  if(output.length===4) break;
 }
 return output;
}

export function composeJoraRequest(options={}) {
 if(!options||typeof options!=="object"||Array.isArray(options)) throw new TypeError("Jora options must be an object.");
 const components=Array.isArray(options.components)?options.components.map(String):[];
 if(!components.length) throw new Error("Select at least one Jora component.");
 unique(components,"Jora component");
 if(components.length>24) throw new Error("Jora composition exceeds 24 components.");
 for(const id of components) if(!Object.hasOwn(COMPONENTS,id)) throw new Error("Unknown Jora component: "+id);
 const locales=Array.isArray(options.locales)?options.locales.map(x=>String(x).toLowerCase()):[];
 if(!locales.length) throw new Error("Select at least one interface language.");
 unique(locales,"interface language");
 if(locales.some(x=>!LOCALES.has(x))) throw new Error("Unsupported interface language.");
 const preferredLocale=String(options.preferredLocale??locales[0]).toLowerCase();
 if(!locales.includes(preferredLocale)) throw new Error("The primary language must be included in the selected locales.");
 const nameStyle=String(options.nameStyle??"balanced");
 if(!STYLES.has(nameStyle)) throw new Error("Unsupported Jora naming style: "+nameStyle);
 const customName=appName(options.name);
 const name=customName||automaticName(components,nameStyle);
 if(name.length>80) throw new Error("Application name exceeds 80 characters.");
 const nameSuggestions=suggestions(components,customName,nameStyle);
 const graphTopology=String(options.graphTopology??"auto");
 if(!Object.hasOwn(TOPOLOGIES,graphTopology)) throw new Error("Unsupported Jora graph topology: "+graphTopology);
 const graphObjective=String(options.graphObjective??"balanced");
 if(!Object.hasOwn(OBJECTIVES,graphObjective)) throw new Error("Unsupported Jora graph objective: "+graphObjective);
 const graphVariants=integer(options.graphVariants??4,1,6,"Graph variants");
 const graphVariation=integer(options.graphVariation??50,0,100,"Graph variation");
 const graphSeed=String(options.graphSeed??"").trim();
 if(graphSeed.length>64) throw new Error("Graph seed exceeds 64 characters.");
 const selectedTargets=Array.isArray(options.languageTargets)?options.languageTargets.map(x=>String(x).toLowerCase()):[];
 unique(selectedTargets,"language target");
 for(const target of selectedTargets) if(!EXTRA_TARGETS.has(target)) throw new Error("Unsupported Jora language target: "+target);
 const languageTargets=["reaper",...selectedTargets];
 const pendingTargets=selectedTargets.filter(x=>!["python","rust","c"].includes(x));
 const graph={topology:graphTopology,objective:graphObjective,seed:graphSeed,variants:graphVariants,variation:graphVariation};
 const request={
  schema:"reaper.jora.request.v1",name,application_name_policy:APPLICATION_NAME_POLICY,
  components,locales,preferred_locale:preferredLocale,
  language_targets:selectedTargets.length?languageTargets:"auto",name_style:nameStyle,graph
 };
 return {
  name,formula:components.map(id=>COMPONENTS[id].label).join(" + "),request,
  generatedLocales:locales,languageTargets,pendingTargets,nameSuggestions,
  applicationNamePolicy:APPLICATION_NAME_POLICY,
  graphPlan:{
   topology:graphTopology,topologyLabel:TOPOLOGIES[graphTopology],
   objective:graphObjective,objectiveLabel:OBJECTIVES[graphObjective],
   variants:graphVariants,variation:graphVariation,seed:graphSeed||"automatic",
   availableTopologies:Object.entries(TOPOLOGIES).map(([id,label])=>({id,label}))
  }
 };
}

const aliases=new Map();
for(const [id,item] of Object.entries(COMPONENTS)) {
 const legacy=({"text.editor":"text_editor","audio.editor":"audio_editor","translation.workspace":"translator","subtitle.editor":"subtitles","notes.workspace":"notes","task.board":"kanban","glossary.manager":"glossary"})[id]||id.replaceAll(".","_");
 aliases.set(legacy,id); aliases.set(id,id);
 for(const alias of item.aliases) aliases.set(alias.toLocaleLowerCase("ru-RU"),id);
}
aliases.set("аудиоредактор","audio.editor");
const LEGACY_COMPONENT_IDS = Object.freeze({
 "text.editor":"text_editor",
 "audio.editor":"audio_editor",
 "translation.workspace":"translator",
 "subtitle.editor":"subtitles",
 "notes.workspace":"notes",
 "task.board":"kanban",
 "glossary.manager":"glossary"
});

export function analyzeJoraFormula(raw) {
 const formula=String(raw??"").trim();
 if(!formula) return {ok:false,error:"Формула пуста.",ids:[],canonicalIds:[],components:[]};
 if(/строго\s+офлайн/iu.test(formula)&&/облачн\w*\s+стриминг/iu.test(formula)) return {ok:false,error:"Несовместимые требования: строго офлайн и облачный стриминг.",ids:[],canonicalIds:[],components:[]};
 const ids=[];
 for(const term of formula.split(/\s*(?:\+|,|;|\bи\b|\band\b)\s*/iu).map(x=>x.trim()).filter(Boolean)) {
  const id=aliases.get(term.toLocaleLowerCase("ru-RU"));
  if(!id) return {ok:false,error:"Неизвестный компонент: "+term,ids:[],canonicalIds:[],components:[]};
  if(ids.includes(id)) return {ok:false,error:"Повторяющийся компонент: "+term,ids:[],canonicalIds:[],components:[]};
  ids.push(id);
 }
 return {
  ok:true,
  ids:ids.map(id=>LEGACY_COMPONENT_IDS[id]||id.replaceAll(".","_")),
  canonicalIds:ids,
  components:ids.map(id=>({id,...COMPONENTS[id]}))
 };
}
export function buildJoraGraph(components,neighborhood=2) {
 const entries=Array.isArray(components)?components:[];
 const radius=Math.max(1,Math.min(8,Number.isInteger(neighborhood)?neighborhood:2));
 const nodes=[{id:"coordinator",kind:"coordinator",label:"Reaper coordinator"}],edges=[];
 const ids=entries.map((entry,index)=>{
  const id=typeof entry==="string"?entry:String(entry?.id??"component-"+index);
  const nodeId="component-"+index; nodes.push({id:nodeId,kind:"component",componentId:id});
  edges.push({from:"coordinator",to:nodeId,kind:"registration"}); return nodeId;
 });
 for(let i=0;i<ids.length;i++) for(let j=1;j<=radius&&i+j<ids.length&&edges.length<entries.length*3;j++) edges.push({from:ids[i],to:ids[i+j],kind:"synergy"});
 return {nodes,edges,growth:"O(N*M*K)"};
}
export function analyzeJora(raw,profile="desktop") {
 const result=analyzeJoraFormula(raw); if(!result.ok) return result;
 const ids=result.canonicalIds || result.ids;
 const isCore=ids.length===3&&["text.editor","audio.editor","translation.workspace"].every(id=>ids.includes(id));
 return {
  ok:true,components:result.components,graph:buildJoraGraph(result.components),
  identity:isCore?{name:"Слововолна",slug:"slovovolna"}:{name:"Jora Workspace",slug:"jora-workspace"},
  status:"browser_preview_only",
  command:"duckos jora create --formula "+JSON.stringify(String(raw).trim())+" --profile "+String(profile),
  languages:[
   {language:"Reaper",role:"generated application core",status:"selected"},
   {language:"Python",role:"content and translation helpers",status:"optional adapter"},
   {language:"Rust or C",role:"bounded native helper",status:"optional adapter"}
  ]
 };
}
