const builtInApps = [
 {id:"files",name:"Files",category:"Workspace",glyph:"▤",tone:"icon-files",description:"A mobile-first entry point for browsing your DAK workspace. File operations are not connected in this preview."},
 {id:"control",name:"Control",category:"Settings",glyph:"◈",tone:"icon-control",description:"Shell preferences and device settings surface. System-level settings require a future native service."},
 {id:"proof",name:"Proof",category:"Diagnostics",glyph:"⌁",tone:"icon-proof",description:"A place for verified build and runtime evidence. Live kernel and hardware telemetry are not connected."},
 {id:"poi",name:"Poi",category:"Notes",glyph:"✎",tone:"icon-poi",description:"A local note workspace. This demo does not sync or persist private notes."},
 {id:"mora",name:"Mora",category:"Shell",glyph:"◫",tone:"icon-control",description:"The DAK shell experience, adapted for a compact touch display."},
 {id:"sentinel",name:"Sentinel",category:"Security",glyph:"◇",tone:"icon-proof",description:"Security status surface. No scanning, monitoring or privileged action is performed."},
 {id:"restore",name:"Restore",category:"Recovery",glyph:"↺",tone:"icon-files",description:"Recovery information and restore planning. No disk or boot changes are available."},
 {id:"bridge",name:"Bridge",category:"Compatibility",glyph:"⇄",tone:"icon-poi",description:"A compatibility and integration overview, without connected system services."}
];
const apps=[...builtInApps];
const screens=[...document.querySelectorAll(".screen")],nav=[...document.querySelectorAll(".nav-item")],library=document.querySelector("#library"),toast=document.querySelector("#toast");
let toastTimer;
function showToast(message){toast.textContent=message;toast.classList.add("show");clearTimeout(toastTimer);toastTimer=setTimeout(()=>toast.classList.remove("show"),2200)}
function screen(id){screens.forEach(s=>s.classList.toggle("hidden",s.id!==id));nav.forEach(n=>n.classList.toggle("active",n.dataset.screen===id));window.scrollTo({top:0,behavior:"smooth"})}
function appTile(app){
 const b=document.createElement("button");b.className="app-tile";b.dataset.app=app.id;
 const icon=document.createElement("span");icon.className="app-icon "+(app.tone||"icon-control");icon.textContent=app.glyph||"•";
 const name=document.createElement("span");name.textContent=app.name;
 const category=document.createElement("small");category.textContent=app.category;
 b.append(icon,name,category);b.addEventListener("click",()=>openApp(app.id));return b;
}
function renderApps(query=""){
 library.replaceChildren();
 apps.filter(a=>(a.name+" "+a.category+" "+(a.description||"")).toLowerCase().includes(query.toLowerCase())).forEach(a=>library.append(appTile(a)));
 if(!library.children.length){const empty=document.createElement("p");empty.className="footnote";empty.textContent="No apps match this search.";library.append(empty)}
}
function addLink(parent,url,label){
 if(typeof url!=="string"||!url.startsWith("https://github.com/Ivan-VHS/"))return;
 const a=document.createElement("a");a.href=url;a.target="_blank";a.rel="noopener noreferrer";a.textContent=label;a.className="integration-link";parent.append(a);
}
function openApp(id){
 const app=apps.find(a=>a.id===id);if(!app){showToast("App is not available in this preview");return}
 const panel=document.querySelector("#panel-content");panel.replaceChildren();
 const card=document.createElement("div");card.className="panel-card";
 const eyebrow=document.createElement("span");eyebrow.className="eyebrow";eyebrow.textContent=(app.category||"SYSTEM").toUpperCase()+" / MOBILE DAK";
 const heading=document.createElement("h2");heading.textContent=app.name;
 const description=document.createElement("p");description.textContent=app.description||"Project integration descriptor.";
 const state=document.createElement("div");state.className="panel-state";state.textContent=app.status?("Adapter maturity · "+app.status):"Preview mode · no privileged system connection";
 card.append(eyebrow,heading,description,state);
 if(app.capability){const cap=document.createElement("p");cap.className="footnote";cap.textContent="Declared capability · "+app.capability;card.append(cap)}
 addLink(card,app.repoUrl,"Open source repository ↗");addLink(card,app.adapterUrl,"Open mobile adapter contract ↗");
 panel.append(card);screen("panel");
}
async function loadEcosystem(){
 try{
  const response=await fetch("./integrations.v1.json",{cache:"no-cache"});
  if(!response.ok)throw new Error("catalogue unavailable");
  const catalog=await response.json();
  if(catalog.contract!=="dak-anthem.mobile.v1"||!Array.isArray(catalog.apps))throw new Error("invalid catalogue");
  const known=new Set(apps.map(a=>a.id));
  for(const item of catalog.apps){if(!item||typeof item.id!=="string"||known.has(item.id)||typeof item.name!=="string")continue;apps.push(item);known.add(item.id)}
  renderApps(document.querySelector("#app-search").value);
 }catch(error){console.warn("DAK ANTHEM ecosystem catalogue:",error)}
}
nav.forEach(n=>n.addEventListener("click",()=>screen(n.dataset.screen)));
document.querySelectorAll("[data-app]").forEach(b=>b.addEventListener("click",()=>openApp(b.dataset.app)));
document.querySelector("#all-apps").addEventListener("click",()=>screen("apps"));
document.querySelector("#back").addEventListener("click",()=>screen("apps"));
document.querySelector("#app-search").addEventListener("input",event=>renderApps(event.target.value));
document.querySelector("#profile").addEventListener("click",()=>showToast("DAK ANTHEM · local preview"));
document.querySelector("#theme-toggle").addEventListener("click",e=>{const b=e.currentTarget,light=b.getAttribute("aria-pressed")!=="true";b.setAttribute("aria-pressed",String(light));document.documentElement.dataset.theme=light?"light":"dark";showToast(light?"Light appearance enabled":"Noir appearance enabled")});
function updateClock(){const now=new Date();document.querySelector("#clock").textContent=now.toLocaleTimeString([], {hour:"2-digit",minute:"2-digit"})}
renderApps();updateClock();loadEcosystem();setInterval(updateClock,30000);
if("serviceWorker" in navigator&&location.protocol!=="file:")navigator.serviceWorker.register("./sw.js").catch(()=>{});
