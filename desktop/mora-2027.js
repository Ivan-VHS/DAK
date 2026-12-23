(() => {
  "use strict";
  const dialog=document.getElementById("appDialog"), body=dialog&&dialog.querySelector(".dialog-body");
  const title=document.getElementById("dialogTitle"), header=dialog&&dialog.querySelector(".dialog-top");
  const toast=document.getElementById("toast");
  if(!dialog||!body||!header||!toast)return;

  const STORE_KEY="duck.mora.unify.workspace.v1", PREFS_KEY="dak.desktop.shell-ux.v1", baseBody=body.innerHTML;
  const projects=[
    ["Duck","OS foundation and Mora desktop shell","https://github.com/Ivan-VHS/DAK","System platform"],
    ["Pytyliki","Hardware characterization and performance evidence","https://github.com/Ivan-VHS/Pytyliki","Workbench"],
    ["Reaper","Programming language, compiler and Studio","https://github.com/Ivan-VHS/Reaper","Developer tools"],
    ["OPlague","Device inventory and driver-package analysis","https://github.com/Ivan-VHS/OPlague","Workbench"],
    ["VentuSample","Deterministic sample generation and workstation","https://github.com/Ivan-VHS/VentuSample","Workstation"],
    ["Kaskad","K3 mathematical research and exact computation","https://github.com/Ivan-VHS/Kaskad","Workbench"],
    ["Ynifed","Decision archive, federation language and evidence","https://github.com/Ivan-VHS/Ynifed","Workbench"],
    ["MEMENTO","Local-first tasks, memos and alerts","https://github.com/Ivan-VHS/MEMENTO","Workbench"],
    ["SAM","Safe auto-merge and repository policy","https://github.com/Ivan-VHS/SAM","Control plane"],
    ["Kungen","Karate learning notebook and practice reference","https://github.com/Ivan-VHS/Kungen","Learning system"]
  ];
  const profiles=[
    {id:"general",name:"Общий",description:"Сбалансированная рабочая среда.",theme:"dark",zoom:1,reducedMotion:false,highContrast:false},
    {id:"focus",name:"Фокус",description:"Сдержанная анимация и высокий контраст.",theme:"dark",zoom:1,reducedMotion:true,highContrast:true},
    {id:"reading",name:"Чтение",description:"Светлая поверхность и увеличенный масштаб.",theme:"light",zoom:1.08,reducedMotion:true,highContrast:false},
    {id:"studio",name:"Студия",description:"Плотная тёмная компоновка для рабочих панелей.",theme:"dark",zoom:.96,reducedMotion:true,highContrast:false}
  ];
  function defaults(){return {contract:STORE_KEY,revision:1,activeProfile:"general",pinned:["Duck","Reaper","MEMENTO"],activity:[]};}
  function load(){
    try{
      const v=JSON.parse(localStorage.getItem(STORE_KEY)||"null");
      if(v&&v.contract===STORE_KEY&&Array.isArray(v.pinned)&&Array.isArray(v.activity)){
        return {contract:STORE_KEY,revision:Number.isInteger(v.revision)?v.revision:1,
          activeProfile:profiles.some(p=>p.id===v.activeProfile)?v.activeProfile:"general",
          pinned:v.pinned.filter(n=>projects.some(p=>p[0]===n)).slice(0,10),
          activity:v.activity.filter(x=>x&&typeof x.message==="string").slice(-60)};
      }
    }catch(_){}
    return defaults();
  }
  let state=load(),activeTab="overview",activeApp="",minimized=new Set(),skipCloseRestore=false,toastTimer=0;
  const make=(tag,cls,text)=>{const n=document.createElement(tag);if(cls)n.className=cls;if(text!==undefined)n.textContent=text;return n;};
  function notify(message){toast.textContent=message;toast.classList.add("visible");clearTimeout(toastTimer);toastTimer=setTimeout(()=>toast.classList.remove("visible"),2800);}
  function persist(){state.revision+=1;try{localStorage.setItem(STORE_KEY,JSON.stringify(state));}catch(_){notify("Хранилище недоступно: изменения доступны только в этой сессии.");}}
  function log(message){state.activity.push({at:new Date().toISOString(),message:String(message).slice(0,240)});state.activity=state.activity.slice(-60);persist();}
  function openRepo(url){const u=new URL(url);if(u.protocol==="https:"&&u.hostname==="github.com")window.open(u.href,"_blank","noopener,noreferrer");}
  function applyProfile(id){
    const p=profiles.find(x=>x.id===id);if(!p)return;state.activeProfile=id;
    try{const old=JSON.parse(localStorage.getItem(PREFS_KEY)||"null")||{version:1};
      localStorage.setItem(PREFS_KEY,JSON.stringify(Object.assign({},old,{version:1,theme:p.theme,zoom:p.zoom,reducedMotion:p.reducedMotion,highContrast:p.highContrast})));
    }catch(_){}
    const shell=document.getElementById("shell");
    if(shell){shell.dataset.theme=p.theme;shell.dataset.reducedMotion=String(p.reducedMotion);shell.dataset.highContrast=String(p.highContrast);shell.style.setProperty("--ux-shell-zoom",String(p.zoom));}
    log("Применён профиль «"+p.name+"»");render();notify("Профиль «"+p.name+"» применён к оболочке.");
  }
  function button(label,run,kind){const b=make("button","unify-button"+(kind?" "+kind:""),label);b.type="button";b.addEventListener("click",run);return b;}
  function stat(label,value,caption){const n=make("article","unify-stat");n.append(make("span","",label),make("strong","",value),make("small","",caption));return n;}
  function pageHead(kicker,h,description,extra){const n=make("header","unify-page-head"),c=make("div");c.append(make("span","unify-kicker",kicker),make("h2","",h),make("p","",description));n.append(c);if(extra)n.append(extra);return n;}
  function section(h,detail){const n=make("div","unify-section-title");n.append(make("h3","",h),make("small","",detail||""));return n;}
  function boundary(parent){const n=make("div","unify-boundary");n.append(make("strong","","Граница интеграции."),make("span","","Каталог, закрепления и профили сохраняются локально. Они не создают сетевые подключения, не запускают нативные приложения и не подтверждают готовность системных сервисов."));parent.append(n);}
  function repoCard(p){
    const [name,description,url,kind]=p,row=make("article","unify-service"),icon=make("div","unify-service-icon",name.slice(0,1)),copy=make("div"),meta=make("div","unify-meta"),actions=make("div","unify-actions");
    copy.append(make("h4","",name),make("p","",description));meta.append(make("span","unify-tag",kind),make("span","unify-tag local","GitHub · источник"));copy.append(meta);
    actions.append(button(state.pinned.includes(name)?"Открепить":"Закрепить",()=>togglePin(name)),button("Репозиторий ↗",()=>openRepo(url),"ghost"));
    row.append(icon,copy,actions);return row;
  }
  function togglePin(name){state.pinned=state.pinned.includes(name)?state.pinned.filter(x=>x!==name):state.pinned.concat(name).slice(-10);log((state.pinned.includes(name)?"Закреплён ":"Откреплён ")+name);render();}
  function overview(main){
    main.append(pageHead("UNIFY / HOME","Общее пространство","Единая локальная точка обзора существующих репозиториев Ivan‑VHS. Здесь хранятся только пользовательские ссылки, профили и история рабочего пространства."));
    const grid=make("div","unify-grid");grid.append(stat("Проектов в каталоге",String(projects.length),"Репозитории владельца"),stat("Закреплено",String(state.pinned.length),"Локальные быстрые ссылки"),stat("Записей истории",String(state.activity.length),"События этой оболочки"));main.append(grid,section("Закреплённые проекты","Открывают страницу репозитория"));
    const list=make("div","unify-service-list"),pinned=projects.filter(p=>state.pinned.includes(p[0]));
    if(!pinned.length)list.append(make("div","unify-empty","Пока ничего не закреплено. Добавьте проект в каталоге."));
    pinned.forEach(p=>list.append(repoCard(p)));main.append(list);boundary(main);
  }
  function catalog(main){
    const add=button("＋ Закрепить все",()=>{state.pinned=projects.map(p=>p[0]);log("Все проекты добавлены в быстрые ссылки");render();},"primary");
    main.append(pageHead("UNIFY / CATALOG","Каталог проектов","Карточки ведут к существующим репозиториям GitHub. Закрепление меняет только локальный список быстрых ссылок.",add));
    const list=make("div","unify-service-list");projects.forEach(p=>list.append(repoCard(p)));main.append(list);boundary(main);
  }
  function profilePage(main){
    main.append(pageHead("UNIFY / PROFILES","Рабочие профили","Эти профили применяют реальные настройки оболочки Mora: тему, масштаб, контрастность и уменьшение движения."));
    const grid=make("div","unify-profile-grid");
    profiles.forEach(p=>{const b=make("button","unify-profile");b.type="button";b.setAttribute("aria-pressed",String(state.activeProfile===p.id));b.append(make("strong","",p.name),make("small","",p.description));
      const tags=make("div","unify-meta");tags.append(make("span","unify-tag",p.theme==="dark"?"Тёмная":"Светлая"),make("span","unify-tag",Math.round(p.zoom*100)+"%"),make("span","unify-tag",p.reducedMotion?"Motion: reduced":"Motion: standard"));b.append(tags);b.addEventListener("click",()=>applyProfile(p.id));grid.append(b);});
    main.append(grid);boundary(main);
  }
  function activity(main){
    const clear=button("Очистить журнал",()=>{state.activity=[];persist();render();notify("Локальный журнал очищен");},"ghost");
    main.append(pageHead("UNIFY / ACTIVITY","Журнал действий","Локальная история профилей и изменений каталога. Очистка не затрагивает проекты GitHub.",clear));
    const list=make("div","unify-log");
    if(!state.activity.length)list.append(make("div","unify-empty","История пока пуста."));
    state.activity.slice().reverse().forEach(item=>{const row=make("div","unify-log-row"),date=new Date(item.at),stamp=Number.isNaN(date.getTime())?"—":date.toLocaleString("ru-RU",{day:"2-digit",month:"2-digit",hour:"2-digit",minute:"2-digit"});row.append(make("time","",stamp),make("p","",item.message));list.append(row);});
    main.append(list);boundary(main);
  }
  function exportState(){
    const payload={contract:STORE_KEY,exportedAt:new Date().toISOString(),revision:state.revision,activeProfile:state.activeProfile,pinned:state.pinned,activity:state.activity};
    const url=URL.createObjectURL(new Blob([JSON.stringify(payload,null,2)],{type:"application/json"})),link=make("a");link.href=url;link.download="mora-unify-workspace.json";document.body.append(link);link.click();link.remove();setTimeout(()=>URL.revokeObjectURL(url),1000);log("Экспортировано локальное рабочее пространство");notify("Экспорт JSON подготовлен");
  }
  function importState(){
    const input=make("input");input.type="file";input.accept="application/json,.json";
    input.addEventListener("change",async()=>{const file=input.files&&input.files[0];if(!file)return;if(file.size>131072){notify("Импорт отклонён: максимум 128 КиБ");return;}
      try{const d=JSON.parse(await file.text());if(d.contract!==STORE_KEY||!Array.isArray(d.pinned)||!Array.isArray(d.activity)||!profiles.some(p=>p.id===d.activeProfile))throw new Error("schema");
        state={contract:STORE_KEY,revision:Math.max(1,Number(d.revision)||1),activeProfile:d.activeProfile,pinned:d.pinned.filter(n=>projects.some(p=>p[0]===n)).slice(0,10),activity:d.activity.filter(x=>x&&typeof x.message==="string"&&typeof x.at==="string").slice(-60)};
        persist();const p=profiles.find(x=>x.id===state.activeProfile),shell=document.getElementById("shell");if(p){try{const old=JSON.parse(localStorage.getItem(PREFS_KEY)||"null")||{version:1};localStorage.setItem(PREFS_KEY,JSON.stringify(Object.assign({},old,{version:1,theme:p.theme,zoom:p.zoom,reducedMotion:p.reducedMotion,highContrast:p.highContrast})));}catch(_){}if(shell){shell.dataset.theme=p.theme;shell.dataset.reducedMotion=String(p.reducedMotion);shell.dataset.highContrast=String(p.highContrast);shell.style.setProperty("--ux-shell-zoom",String(p.zoom));}}
        render();notify("Рабочее пространство восстановлено");
      }catch(_){notify("Импорт отклонён: неверная схема или данные");}
    });input.click();
  }
  function settings(main){
    main.append(pageHead("UNIFY / SETTINGS","Данные и переносимость","Экспортируйте или восстанавливайте локальный каталог закреплений, активный профиль и журнал событий."));
    const card=make("section","unify-card");card.append(make("h3","","Резервная копия рабочего пространства"));
    const note=make("p","","JSON содержит только настройки этой панели. В нём нет токенов, паролей, приватных ключей или содержимого репозиториев.");note.style.cssText="color:var(--muted);font-size:10px;line-height:1.55";
    const actions=make("div","unify-actions");actions.append(button("Экспорт JSON",exportState,"primary"),button("Импорт JSON",importState,"ghost"),
      button("Сбросить каталог",()=>{if(!confirm("Сбросить локальные закрепления и журнал?"))return;state=defaults();persist();render();notify("Локальное пространство сброшено");},"ghost"));
    card.append(note,actions);main.append(card);boundary(main);
  }
  function render(){
    body.replaceChildren();const root=make("section","unify-shell"),nav=make("nav","unify-nav");nav.setAttribute("aria-label","Навигация Unify");nav.append(make("span","unify-eyebrow","UNIFY"));
    const tabs=[["overview","⌂","Обзор"],["catalog","▦","Каталог"],["profiles","◷","Профили"],["activity","↻","История"],["settings","⚙","Настройки"]];
    tabs.forEach(([id,mark,label])=>{const b=make("button","unify-tab");b.type="button";b.setAttribute("aria-current",activeTab===id?"page":"false");b.append(make("span","unify-tab-mark",mark),make("span","",label));b.addEventListener("click",()=>{activeTab=id;render();});nav.append(b);});
    const main=make("main","unify-main");if(activeTab==="catalog")catalog(main);else if(activeTab==="profiles")profilePage(main);else if(activeTab==="activity")activity(main);else if(activeTab==="settings")settings(main);else overview(main);
    root.append(nav,main);body.append(root);
  }
  function installWindowControls(){
    if(header.querySelector(".wm-window-actions"))return;
    const group=make("div","wm-window-actions"),min=make("button","wm-window-control","—"),max=make("button","wm-window-control","□"),close=document.getElementById("dialogClose");
    min.type=max.type="button";min.title="Свернуть";min.setAttribute("aria-label","Свернуть окно");max.title="Развернуть / восстановить";max.setAttribute("aria-label","Развернуть или восстановить окно");
    min.addEventListener("click",minimizeWindow);max.addEventListener("click",()=>{const wasMaximized=dialog.classList.contains("is-maximized");if(wasMaximized){dialog.classList.remove("is-maximized");dialog.style.position=dialog.dataset.restorePosition||"";dialog.style.left=dialog.dataset.restoreLeft||"";dialog.style.top=dialog.dataset.restoreTop||"";dialog.style.margin=dialog.dataset.restoreMargin||"";dialog.style.transform=dialog.dataset.restoreTransform||"";}else{dialog.dataset.restorePosition=dialog.style.position||"";dialog.dataset.restoreLeft=dialog.style.left||"";dialog.dataset.restoreTop=dialog.style.top||"";dialog.dataset.restoreMargin=dialog.style.margin||"";dialog.dataset.restoreTransform=dialog.style.transform||"";dialog.style.position="";dialog.style.left="";dialog.style.top="";dialog.style.margin="";dialog.style.transform="";dialog.classList.add("is-maximized");}max.setAttribute("aria-pressed",String(!wasMaximized));});
    group.append(min,max);header.insertBefore(group,close);
  }
  function renderMinimized(){
    const strip=document.getElementById("moraWindowStrip");if(!strip)return;strip.replaceChildren();strip.hidden=minimized.size===0;
    minimized.forEach(name=>{const b=make("button","mora-window-chip",name);b.type="button";b.addEventListener("click",()=>{minimized.delete(name);renderMinimized();const target=Array.from(document.querySelectorAll("[data-app]")).find(n=>n.dataset.app===name);if(target)target.click();else notify("Точка запуска приложения не найдена");});strip.append(b);});
  }
  function minimizeWindow(){
    const name=(activeApp||(title&&title.textContent)||"Приложение").trim();if(!name)return;minimized.add(name);renderMinimized();skipCloseRestore=true;dialog.close();
    dialog.classList.remove("is-maximized","is-dragging");dialog.style.left="";dialog.style.top="";dialog.style.position="";dialog.style.margin="";dialog.style.transform="";notify("Окно «"+name+"» свёрнуто");
  }
  function restoreBody(){body.innerHTML=baseBody;}
  function installDrag(){
    let drag=null;
    header.addEventListener("pointerdown",e=>{if(e.button!==0||e.target.closest(".wm-window-actions,.dialog-close")||dialog.classList.contains("is-maximized"))return;
      const r=dialog.getBoundingClientRect();drag={x:e.clientX,y:e.clientY,left:r.left,top:r.top};dialog.style.position="fixed";dialog.style.margin="0";dialog.style.left=r.left+"px";dialog.style.top=r.top+"px";dialog.style.transform="none";header.setPointerCapture(e.pointerId);dialog.classList.add("is-dragging");});
    header.addEventListener("pointermove",e=>{if(!drag)return;const left=Math.max(0,Math.min(innerWidth-dialog.offsetWidth,drag.left+e.clientX-drag.x)),top=Math.max(0,Math.min(innerHeight-60,drag.top+e.clientY-drag.y));dialog.style.left=left+"px";dialog.style.top=top+"px";});
    const stop=()=>{drag=null;dialog.classList.remove("is-dragging");};header.addEventListener("pointerup",stop);header.addEventListener("pointercancel",stop);
  }
  dialog.addEventListener("close",e=>{
    if(skipCloseRestore){skipCloseRestore=false;e.stopImmediatePropagation();dialog.classList.remove("newsroom-open","file-workbench-open","is-maximized","is-dragging");const frame=document.getElementById("newsroomFrame"),files=document.getElementById("fileWorkbench");if(frame)frame.hidden=true;if(files)files.hidden=true;body.hidden=false;restoreBody();}
    else{dialog.classList.remove("is-maximized","is-dragging");dialog.style.left="";dialog.style.top="";dialog.style.position="";dialog.style.margin="";dialog.style.transform="";restoreBody();activeApp="";}
  },true);
  document.addEventListener("click",e=>{
    const trigger=e.target.closest("[data-app]");if(!trigger)return;const name=trigger.dataset.app;activeApp=name;
    if(name!=="Unify"){restoreBody();return;}
    setTimeout(()=>{if(dialog.open&&title&&title.textContent==="Unify")render();},0);
  },true);
  document.getElementById("dialogClose")?.addEventListener("click",()=>{minimized.delete(activeApp);renderMinimized();});
  document.addEventListener("keydown",e=>{if(e.altKey&&e.key==="F4"&&dialog.open){e.preventDefault();dialog.close();}});
  installWindowControls();installDrag();
})();