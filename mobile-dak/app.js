const systemApps=[
 {id:"files",name:"Files",category:"Workspace",glyph:"▤",tone:"icon-files",description:"A mobile-first entry point for browsing your DAK workspace. File operations need the native file provider."},
 {id:"control",name:"Control",category:"Settings",glyph:"◈",tone:"icon-control",description:"Shell preferences and device settings surface. System-level settings require an authorized native service."},
 {id:"proof",name:"Proof",category:"Diagnostics",glyph:"⌁",tone:"icon-proof",description:"A place for verified build and runtime evidence. Kernel and hardware telemetry are not fabricated."},
 {id:"poi",name:"Poi",category:"Notes",glyph:"✎",tone:"icon-poi",description:"A local note workspace preview. Persistent personal records are provided by the native MEMENTO Pocket module."},
 {id:"mora",name:"Mora",category:"Shell",glyph:"◫",tone:"icon-control",description:"The DAK shell experience, adapted for a compact touch display."},
 {id:"sentinel",name:"Sentinel",category:"Security",glyph:"◇",tone:"icon-proof",description:"Security status surface. No scanning, monitoring or privileged action is performed by this preview."},
 {id:"restore",name:"Restore",category:"Recovery",glyph:"↺",tone:"icon-files",description:"Recovery information and restore planning. No disk or boot changes are available."},
 {id:"bridge",name:"Bridge",category:"Compatibility",glyph:"⇄",tone:"icon-poi",description:"A compatibility and integration overview, without ungranted system services."}
];
let apps=[...systemApps];
let currentSearch="";
const screens=[...document.querySelectorAll(".screen")];
const nav=[...document.querySelectorAll(".nav-item")];
const library=document.querySelector("#library");
const toast=document.querySelector("#toast");
let toastTimer;

function showToast(message){
 toast.textContent=message;
 toast.classList.add("show");
 clearTimeout(toastTimer);
 toastTimer=setTimeout(()=>toast.classList.remove("show"),2200);
}
function screen(id){
 screens.forEach(s=>s.classList.toggle("hidden",s.id!==id));
 nav.forEach(n=>n.classList.toggle("active",n.dataset.screen===id));
 window.scrollTo({top:0,behavior:"smooth"});
}
function appTile(app){
 const button=document.createElement("button");
 button.className="app-tile";
 button.dataset.app=app.id;
 const icon=document.createElement("span");
 icon.className="app-icon "+(app.tone||"icon-control");
 icon.textContent=app.glyph||"◈";
 const name=document.createElement("span");
 name.textContent=app.name;
 const category=document.createElement("small");
 category.textContent=app.statusLabel||app.category;
 button.append(icon,name,category);
 button.addEventListener("click",()=>openApp(app.id));
 return button;
}
function renderApps(query=currentSearch){
 currentSearch=query;
 library.replaceChildren();
 const visible=apps.filter(app=>
  (app.name+" "+app.category+" "+(app.description||"")+" "+(app.statusLabel||""))
   .toLowerCase().includes(query.toLowerCase())
 );
 visible.forEach(app=>library.append(appTile(app)));
 if(visible.length===0){
  const empty=document.createElement("p");
  empty.className="footnote";
  empty.textContent="No apps or projects match this search.";
  library.append(empty);
 }
}
function addText(parent,tag,className,value){
 const element=document.createElement(tag);
 if(className)element.className=className;
 element.textContent=value;
 parent.append(element);
 return element;
}
function addProjectLink(parent,label,url){
 if(!url||!/^https:\/\//.test(url))return;
 const link=document.createElement("a");
 link.className="text-button";
 link.href=url;
 link.target="_blank";
 link.rel="noopener noreferrer";
 link.textContent=label;
 parent.append(link);
}
function openApp(id){
 const app=apps.find(item=>item.id===id);
 if(!app){showToast("App is not available in this preview");return;}
 const root=document.createElement("div");
 root.className="panel-card";
 addText(root,"span","eyebrow",String(app.category||"DAK").toUpperCase()+" / MOBILE DAK");
 addText(root,"h2","",app.name);
 addText(root,"p","",app.description||"Project information is unavailable.");
 if(app.statusLabel)addText(root,"div","panel-state",app.statusLabel+" · "+(app.mobileSurface||"See canonical project"));
 if(app.available&&app.available.length){
  addText(root,"h3","","Available mobile scope");
  app.available.forEach(value=>addText(root,"p","", "• "+value));
 }
 if(app.notAvailable&&app.notAvailable.length){
  addText(root,"h3","","Not provided by this mobile adapter");
  app.notAvailable.forEach(value=>addText(root,"p","", "— "+value));
 }
 addProjectLink(root,"OPEN CANONICAL REPOSITORY ↗",app.repoUrl);
 addProjectLink(root,"OPEN PRODUCT / HANDBOOK ↗",app.productUrl);
 document.querySelector("#panel-content").replaceChildren(root);
 screen("panel");
}
function productStatus(product){
 const map={
  "android-companion-preview":"DAK NATIVE SHELL",
  "native-provider-bounded":"NATIVE READ-ONLY PROVIDER",
  "native-i64-expression-slice":"NATIVE REAPER I64 SLICE",
  "typed-read-only-adapter-import-pending":"READ-ONLY IMPORT PENDING",
  "native-offline-preview":"NATIVE OFFLINE PCM",
  "native-k3-int64-slice":"NATIVE K3 INT64",
  "native-rift-capsule-local":"NATIVE RIFT / CAPSULE",
  "canonical-repository-link-only":"CANONICAL PROJECT LINK",
  "policy-reference-only":"POLICY REFERENCE ONLY",
  "published-handbook-link-only":"PUBLISHED HANDBOOK"
 };
 return map[product.mobile?.status]||"REFERENCE ONLY";
}
async function loadEcosystemCatalog(){
 try{
  const response=await fetch("./contracts/ecosystem-catalog.v1.json",{cache:"no-cache"});
  if(!response.ok)throw new Error("catalog request failed");
  const catalog=await response.json();
  if(catalog.contract!=="dak-anthem.ecosystem-catalog.v1"||catalog.version!==1||!Array.isArray(catalog.products))throw new Error("catalog contract mismatch");
  const icons={diagnostics:"⌁","developer-tools":"⌘","device-evidence":"◇",audio:"♫",mathematics:"∑","personal-workspace":"✎",knowledge:"▧","delivery-policy":"⇢",learning:"道","mobile-platform":"◈"};
  const projectApps=catalog.products.map(product=>({
   id:product.id,
   name:product.name,
   category:product.category||"Ecosystem",
   glyph:icons[product.category]||"◈",
   tone:"icon-control",
   description:product.summary,
   statusLabel:productStatus(product),
   mobileSurface:(product.mobile?.surfaces||[]).join(" · ")||product.mobile?.status||"Reference",
   available:product.mobile?.available||[],
   notAvailable:product.mobile?.notAvailable||[],
   repoUrl:product.links?.repository,
   productUrl:product.links?.product
  }));
  apps=[...systemApps,...projectApps];
  renderApps(currentSearch);
  const projectCount=projectApps.length;
  document.querySelector("#catalog-count").textContent=projectCount+" PROJECTS / 8 SHELL TOOLS";
 }catch(error){
  document.querySelector("#catalog-count").textContent="PROJECT CATALOG UNAVAILABLE";
  showToast("Project catalogue could not be loaded");
 }
}
nav.forEach(item=>item.addEventListener("click",()=>screen(item.dataset.screen)));
document.querySelectorAll("[data-app]").forEach(button=>button.addEventListener("click",()=>openApp(button.dataset.app)));
document.querySelector("#all-apps").addEventListener("click",()=>screen("apps"));
document.querySelector("#back").addEventListener("click",()=>screen("apps"));
document.querySelector("#app-search").addEventListener("input",event=>renderApps(event.target.value));
document.querySelector("#profile").addEventListener("click",()=>showToast("DAK ANTHEM · local preview"));
document.querySelector("#theme-toggle").addEventListener("click",event=>{
 const button=event.currentTarget;
 const light=button.getAttribute("aria-pressed")!=="true";
 button.setAttribute("aria-pressed",String(light));
 document.documentElement.dataset.theme=light?"light":"dark";
 showToast(light?"Light appearance enabled":"Noir appearance enabled");
});
function updateClock(){
 const now=new Date();
 document.querySelector("#clock").textContent=now.toLocaleTimeString([],{hour:"2-digit",minute:"2-digit"});
}
renderApps();
updateClock();
setInterval(updateClock,30000);
loadEcosystemCatalog();
if("serviceWorker"in navigator&&location.protocol!=="file:"){
 navigator.serviceWorker.register("./sw.js").catch(()=>{});
}
