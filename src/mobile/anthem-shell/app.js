(() => {
"use strict";
const root=document.documentElement;
const screens=new Map(Array.from(document.querySelectorAll(".screen")).map((screen)=>[screen.id.replace("screen-",""),screen]));
const navButtons=Array.from(document.querySelectorAll("[data-screen]"));
const appTiles=Array.from(document.querySelectorAll("[data-app]"));
const search=document.getElementById("app-search");
const themeChoice=document.getElementById("theme-choice");
const motionState=document.getElementById("motion-state");
const clock=document.getElementById("clock");
function showScreen(id){
  if(!screens.has(id))return;
  for(const [key,screen] of screens){const active=key===id;screen.hidden=!active;screen.classList.toggle("is-visible",active);}
  for(const button of navButtons){const active=button.dataset.screen===id;button.classList.toggle("is-active",active);if(active)button.setAttribute("aria-current","page");else button.removeAttribute("aria-current");}
}
for(const button of navButtons)button.addEventListener("click",()=>showScreen(button.dataset.screen));
function filterApps(){
  const query=(search?.value??"").trim().toLocaleLowerCase();
  for(const tile of appTiles)tile.hidden=query.length>0&&!tile.textContent.toLocaleLowerCase().includes(query);
}
search?.addEventListener("input",filterApps);
const allowedThemes=new Set(["dark","light"]);
let savedTheme="dark";
try{const candidate=window.localStorage.getItem("dak.anthem.theme.v1");if(allowedThemes.has(candidate))savedTheme=candidate;}catch{/* Storage is optional. */}
function applyTheme(theme,persist){
  if(!allowedThemes.has(theme))theme="dark";
  root.dataset.theme=theme;
  if(themeChoice)themeChoice.value=theme;
  if(persist){try{window.localStorage.setItem("dak.anthem.theme.v1",theme);}catch{/* The active page theme remains valid. */}}
}
themeChoice?.addEventListener("change",()=>applyTheme(themeChoice.value,true));
applyTheme(savedTheme,false);
function updateClock(){
  if(clock)clock.textContent=new Intl.DateTimeFormat(undefined,{hour:"2-digit",minute:"2-digit",hour12:false}).format(new Date());
}
updateClock();
window.setInterval(updateClock,30000);
if(motionState)motionState.textContent=window.matchMedia("(prefers-reduced-motion: reduce)").matches?"REDUCED":"SYSTEM DEFAULT";
/* Catalogue tiles do not invoke arbitrary URLs, host shells or privileged operations. */
for(const tile of appTiles){
  tile.addEventListener("click",()=>{
    const appName=tile.querySelector("strong")?.textContent??"Приложение";
    tile.querySelector(".launch-note")?.remove();
    const note=document.createElement("small");
    note.className="launch-note";
    note.textContent="NOT INSTALLED / LAUNCH PROVIDER OFFLINE";
    note.setAttribute("role","status");
    tile.append(note);
    tile.setAttribute("aria-label",appName+": launch provider unavailable");
  });
}
showScreen("today");
})();
