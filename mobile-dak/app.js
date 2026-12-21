const apps=[
 {id:"command",name:"Command",category:"System",glyph:"⌘",tone:"icon-control",description:"Operational overview and capability ledger. Live metrics appear only when a trusted native provider is connected."},
 {id:"archive",name:"Archive",category:"Files",glyph:"▤",tone:"icon-files",description:"Project and document categories. This preview has no filesystem provider and does not invent file counts or storage sizes."},
 {id:"evidence",name:"Evidence",category:"Analysis",glyph:"◎",tone:"icon-proof",description:"Evidence records and case timelines. No source is attached in this local preview."},
 {id:"terminal",name:"Terminal",category:"Developer",glyph:">_",tone:"icon-poi",description:"A simulated diagnostic display. It does not execute commands or expose a host shell."},
 {id:"poi",name:"Poi",category:"Notes",glyph:"✎",tone:"icon-poi",description:"A local note workspace. This demo does not sync or persist private notes."},
 {id:"mora",name:"Mora",category:"Shell",glyph:"◫",tone:"icon-control",description:"The DAK desktop shell experience, kept separate from the BLACKLINE mobile visual profile."},
 {id:"sentinel",name:"Sentinel",category:"Security",glyph:"◇",tone:"icon-proof",description:"Security status surface. No scanning, monitoring or privileged action is performed."},
 {id:"restore",name:"Restore",category:"Recovery",glyph:"↺",tone:"icon-files",description:"Recovery information and restore planning. No disk or boot changes are available."},
 {id:"bridge",name:"Bridge",category:"Compatibility",glyph:"⇄",tone:"icon-poi",description:"A compatibility and integration overview, without connected system services."}
];
const screens=[...document.querySelectorAll(".screen")],nav=[...document.querySelectorAll(".nav-item")],library=document.querySelector("#library"),toast=document.querySelector("#toast");
let toastTimer;
function showToast(message){toast.textContent=message;toast.classList.add("show");clearTimeout(toastTimer);toastTimer=setTimeout(()=>toast.classList.remove("show"),2200)}
function screen(id){screens.forEach(s=>s.classList.toggle("hidden",s.id!==id));nav.forEach(n=>n.classList.toggle("active",n.dataset.screen===id));window.scrollTo({top:0,behavior:"smooth"})}
function appTile(app){const b=document.createElement("button");b.className="app-tile";b.dataset.app=app.id;b.innerHTML='<span class="app-icon '+app.tone+'">'+app.glyph+'</span><span>'+app.name+'</span><small>'+app.category+'</small>';b.addEventListener("click",()=>openApp(app.id));return b}
function renderApps(query=""){library.replaceChildren();apps.filter(a=>(a.name+" "+a.category).toLowerCase().includes(query.toLowerCase())).forEach(a=>library.append(appTile(a)));if(!library.children.length){const empty=document.createElement("p");empty.className="footnote";empty.textContent="No apps match this search.";library.append(empty)}}
function openApp(id){const app=apps.find(a=>a.id===id);if(!app){showToast("App is not available in this preview");return}let extra="";
if(id==="archive")extra='<div class="panel-state"><strong>ARCHIVE INDEX / UNAVAILABLE</strong><p>Projects · Development · Media · Documents · Knowledge · Archive</p><small>No filesystem provider is connected. No file counts or sizes are available.</small></div>';
if(id==="evidence")extra='<div class="panel-state"><strong>EVIDENCE / EMPTY</strong><p>No evidence sources are attached. Provenance and timestamps will appear when a trusted source is connected.</p></div>';
if(id==="terminal")extra='<pre class="terminal-output">DAK ANTHEM / BLACKLINE [SIMULATION]\nSession       : local browser preview\nKernel        : not connected\nNative host   : unavailable\nCommand exec  : disabled\nEvidence      : no source attached</pre>';
if(id==="command")extra='<div class="panel-state"><strong>COMMAND / LOCAL PREVIEW</strong><p>CPU · RAM · storage · battery · network</p><small>Live values are unavailable until their providers are connected.</small></div>';
document.querySelector("#panel-content").innerHTML='<div class="panel-card"><span class="eyebrow">'+app.category.toUpperCase()+' / BLACKLINE</span><h2>'+app.name+'</h2><p>'+app.description+'</p><div class="panel-state">Preview mode · no privileged system connection</div>'+extra+'</div>';screen("panel")}
nav.forEach(n=>n.addEventListener("click",()=>screen(n.dataset.screen)));
document.querySelectorAll("[data-app]").forEach(b=>b.addEventListener("click",()=>openApp(b.dataset.app)));
document.querySelector("#all-apps").addEventListener("click",()=>screen("apps"));
document.querySelector("#back").addEventListener("click",()=>screen("apps"));
document.querySelector("#app-search").addEventListener("input",e=>renderApps(e.target.value));
document.querySelector("#profile").addEventListener("click",()=>showToast("DAK ANTHEM · BLACKLINE · local preview"));
document.querySelector("#theme-toggle").addEventListener("click",e=>{const b=e.currentTarget,light=b.getAttribute("aria-pressed")!=="true";b.setAttribute("aria-pressed",String(light));document.documentElement.dataset.theme=light?"light":"dark";showToast(light?"Paper appearance enabled":"BLACKLINE appearance enabled")});
function updateClock(){const now=new Date();document.querySelector("#clock").textContent=now.toLocaleTimeString([], {hour:"2-digit",minute:"2-digit"})}
renderApps();updateClock();setInterval(updateClock,30000);
if("serviceWorker" in navigator && location.protocol!=="file:")navigator.serviceWorker.register("./sw.js").catch(()=>{});
