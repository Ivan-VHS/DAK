(() => {
  "use strict";
  const KEY="dak.anthem.shell-ux.v1";
  const defaults={version:1,theme:"dark",reduceMotion:false,highContrast:false,oneHand:false,powerSaver:false,focusUntil:0,fontScale:1,pinnedApps:["files","control","poi","proof"],notifications:[],queue:[]};
  const $=(q,r)=> (r||document).querySelector(q), $$=(q,r)=>Array.from((r||document).querySelectorAll(q));
  const clone=o=>JSON.parse(JSON.stringify(o));
  let state; try { const saved=JSON.parse(localStorage.getItem(KEY)||"null"); state=saved&&saved.version===1?Object.assign(clone(defaults),saved):clone(defaults); } catch(_){state=clone(defaults);}
  state.notifications=Array.isArray(state.notifications)?state.notifications.slice(-80):[];
  state.queue=Array.isArray(state.queue)?state.queue.slice(-256):[];
  state.pinnedApps=Array.isArray(state.pinnedApps)?state.pinnedApps.slice(0,32):clone(defaults.pinnedApps);
  let toastTimer=0,focusTimer=0,previousScreen="home",sheetReturnFocus=null;
  const persist=()=>{try{localStorage.setItem(KEY,JSON.stringify(state));}catch(_){}};
  const el=(tag,cls,txt)=>{const n=document.createElement(tag);if(cls)n.className=cls;if(txt!==undefined)n.textContent=txt;return n;};
  function toast(title,detail,undo){const box=$("#toast");if(!box)return;box.replaceChildren();box.append(el("span","",detail?title+" · "+detail:title));if(undo){const b=el("button","ux-undo","Отменить");b.type="button";b.onclick=()=>{undo();box.classList.remove("show");toast("Действие отменено");};box.append(b);}box.classList.add("show");clearTimeout(toastTimer);toastTimer=setTimeout(()=>box.classList.remove("show"),4200);}
  function enqueue(kind,payload){state.queue.push({id:"dak-"+Date.now().toString(36)+"-"+Math.random().toString(36).slice(2,7),kind,payload,attempts:0,status:"local-only",createdAt:new Date().toISOString()});state.queue=state.queue.slice(-256);persist();updateQueue();}
  function updateQueue(){let badge=$(".ux-queue");if(!badge){badge=el("span","ux-queue");$(".status-right")?.append(badge);}if(badge)badge.textContent=state.queue.length?"LOCAL "+state.queue.length:"LOCAL";}
  function apply(){const r=document.documentElement;r.dataset.theme=state.theme;r.dataset.reduceMotion=String(state.reduceMotion);r.dataset.highContrast=String(state.highContrast);r.dataset.oneHand=String(state.oneHand);r.dataset.powerSaver=String(state.powerSaver);r.style.setProperty("--ux-font-scale",String(state.fontScale));$("#theme-toggle")?.setAttribute("aria-pressed",String(state.theme==="light"));$("#motion-toggle")?.setAttribute("aria-pressed",String(state.reduceMotion));clearTimeout(focusTimer);if(state.focusUntil>Date.now()){focusTimer=setTimeout(()=>{state.focusUntil=0;persist();renderTools();toast("Фокус завершён","Уведомления снова доступны");},Math.min(state.focusUntil-Date.now(),2147483000));}else state.focusUntil=0;updateQueue();persist();}
  function sheet(title,content,focus){
    closeSheet();
    sheetReturnFocus=document.activeElement;
    const overlay=el("div","ux-overlay"),panel=el("section","ux-sheet");
    const head=el("header","ux-sheet-head"),label=el("div"),heading=el("h2","",title);
    heading.id="dak-anthem-dialog-title";
    label.append(el("small","","DAK ANTHEM / SHELL"),heading);
    panel.setAttribute("role","dialog");
    panel.setAttribute("aria-modal","true");
    panel.setAttribute("aria-labelledby",heading.id);
    panel.tabIndex=-1;
    const close=el("button","ux-close","×");
    close.type="button";
    close.setAttribute("aria-label","Закрыть окно");
    head.append(label,close);
    const body=el("div","ux-sheet-body");
    body.append(content);
    panel.append(head,body);
    overlay.append(panel);
    document.body.append(overlay);
    close.onclick=closeSheet;
    overlay.onclick=e=>{if(e.target===overlay)closeSheet();};
    overlay.addEventListener("keydown",event=>{
      if(event.key!=="Tab")return;
      const nodes=Array.from(panel.querySelectorAll('a[href],button:not([disabled]),input:not([disabled]),select:not([disabled]),textarea:not([disabled]),[tabindex]:not([tabindex="-1"])'));
      if(!nodes.length){event.preventDefault();panel.focus();return;}
      const first=nodes[0],last=nodes[nodes.length-1];
      if(event.shiftKey&&document.activeElement===first){event.preventDefault();last.focus();}
      else if(!event.shiftKey&&document.activeElement===last){event.preventDefault();first.focus();}
    });
    const initial=focus||panel.querySelector("input,button")||panel;
    initial.focus({preventScroll:true});
  }
  function closeSheet(){
    const overlay=$(".ux-overlay");
    if(!overlay)return;
    overlay.remove();
    const target=sheetReturnFocus;
    sheetReturnFocus=null;
    if(target&&target.isConnected&&typeof target.focus==="function")target.focus({preventScroll:true});
  }
  function action(label,run,cls){const b=el("button",cls||"ux-action",label);b.type="button";b.onclick=run;return b;}
  function go(id){const n=$('.nav-item[data-screen="'+id+'"]');if(n)n.click();}
  function pref(key,value){const old=state[key];state[key]=value;enqueue("preference.set",{key,value});apply();renderTools();toast("Настройка сохранена","Локально на устройстве",()=>{state[key]=old;enqueue("preference.undo",{key,value:old});apply();renderTools();});}
  function focus(minutes){state.focusUntil=Date.now()+minutes*60000;enqueue("focus.start",{minutes});apply();renderTools();toast("Фокус включён","На "+minutes+" минут");}
  function exportSettings(){const payload={contract:"dak.anthem.preferences.v1",exportedAt:new Date().toISOString(),preferences:{theme:state.theme,reduceMotion:state.reduceMotion,highContrast:state.highContrast,oneHand:state.oneHand,powerSaver:state.powerSaver,fontScale:state.fontScale,pinnedApps:state.pinnedApps}};const url=URL.createObjectURL(new Blob([JSON.stringify(payload,null,2)],{type:"application/json"}));const a=el("a");a.href=url;a.download="dak-anthem-settings.json";a.click();URL.revokeObjectURL(url);toast("Резервная копия создана");}
  function importSettings(){const input=el("input");input.type="file";input.accept="application/json";input.onchange=async()=>{const f=input.files&&input.files[0];if(!f||f.size>65536){toast("Импорт отклонён","Максимум 64 КиБ");return;}try{const d=JSON.parse(await f.text()),p=d.preferences;if(d.contract!=="dak.anthem.preferences.v1"||!p||!["dark","light"].includes(p.theme)||!Number.isFinite(p.fontScale)||p.fontScale<.8||p.fontScale>1.4)throw Error();["reduceMotion","highContrast","oneHand","powerSaver"].forEach(k=>{if(typeof p[k]!=="boolean")throw Error();});state.theme=p.theme;state.fontScale=p.fontScale;state.pinnedApps=Array.isArray(p.pinnedApps)&&p.pinnedApps.length<=32&&p.pinnedApps.every(x=>typeof x==="string"&&x.length<=80)?p.pinnedApps:clone(defaults.pinnedApps);state.reduceMotion=p.reduceMotion;state.highContrast=p.highContrast;state.oneHand=p.oneHand;state.powerSaver=p.powerSaver;apply();renderTools();toast("Настройки импортированы");}catch(_){toast("Импорт отклонён","Формат или значения неверны");}};input.click();}
  const commands=[["Главный экран","home workspace",()=>go("home")],["Библиотека приложений","apps launcher",()=>go("apps")],["Настройки","settings control",()=>go("settings")],["Переключить тему","theme appearance",()=>pref("theme",state.theme==="dark"?"light":"dark")],["Уменьшить анимацию","motion accessibility",()=>pref("reduceMotion",!state.reduceMotion)],["Высокая контрастность","contrast vision",()=>pref("highContrast",!state.highContrast)],["Режим одной руки","reachability",()=>pref("oneHand",!state.oneHand)],["Энергосбережение","battery",()=>pref("powerSaver",!state.powerSaver)],["Фокус 30 минут","quiet do not disturb",()=>focus(30)],["История уведомлений","notification history",openNotifications],["Экспорт настроек","backup",exportSettings]];
  function palette(){const wrap=el("div"),input=el("input","ux-search");input.type="search";input.placeholder="Найти команду, приложение или настройку";input.setAttribute("aria-label","Командная палитра");const results=el("div","ux-results");function draw(){results.replaceChildren();const q=input.value.toLowerCase().trim(),items=commands.filter(x=>(x[0]+" "+x[1]).toLowerCase().includes(q));$$(".app-tile[data-app]").forEach(tile=>{const name=tile.textContent||tile.dataset.app;if((name+" "+tile.dataset.app).toLowerCase().includes(q))items.push(["Открыть "+name,"app",()=>tile.click()]);});items.slice(0,20).forEach(x=>results.append(action(x[0],()=>{closeSheet();x[2]();})));if(!results.children.length)results.append(el("p","ux-empty","Ничего не найдено. Попробуйте синоним или название приложения."));}input.oninput=draw;input.onkeydown=e=>{if(e.key==="Enter")$(".ux-action",results)?.click();};wrap.append(input,results);sheet("Командная палитра",wrap,input);draw();}
  function openNotifications(){const body=el("div");body.append(el("p","ux-muted",state.focusUntil>Date.now()?"Фокус включён. События хранятся локально.":"Локальная история; системный notification daemon не подключён."));const groups={};state.notifications.slice().reverse().forEach(n=>(groups[n.group||"DAK"]||(groups[n.group||"DAK"]=[])).push(n));Object.keys(groups).forEach(g=>{body.append(el("h3","ux-group-title",g+" · "+groups[g].length));groups[g].slice(0,10).forEach(n=>{const row=el("article","ux-notice");row.append(el("strong","",n.title),el("small","",new Date(n.at).toLocaleString()));if(n.detail)row.append(el("p","",n.detail));body.append(row);});});if(!state.notifications.length)body.append(el("p","ux-empty","Пока нет уведомлений."));body.append(action("Очистить историю",()=>{const old=state.notifications;state.notifications=[];persist();closeSheet();toast("История очищена","",()=>{state.notifications=old;persist();});}));sheet("Уведомления",body);}
  function renderTools(){let root=$("#ux-mobile-tools");if(root)root.remove();root=el("section","ux-mobile-tools");root.id="ux-mobile-tools";const title=el("div","ux-tools-title");title.append(el("span","ux-eyebrow","БЫСТРЫЕ ДЕЙСТВИЯ"),action("Палитра ⌘K",palette,"ux-quiet"));const grid=el("div","ux-control-grid");[["Тема",state.theme==="dark"?"Тёмная":"Светлая",()=>pref("theme",state.theme==="dark"?"light":"dark")],["Фокус",state.focusUntil>Date.now()?"Включён":"Выключен",()=>{state.focusUntil>Date.now()?(state.focusUntil=0,apply(),renderTools(),toast("Фокус выключен")):focus(30);}],["Анимация",state.reduceMotion?"Снижена":"Обычная",()=>pref("reduceMotion",!state.reduceMotion)],["Одна рука",state.oneHand?"Включена":"Выключена",()=>pref("oneHand",!state.oneHand)],["Контраст",state.highContrast?"Высокий":"Стандартный",()=>pref("highContrast",!state.highContrast)],["Энергия",state.powerSaver?"Экономия":"Обычный",()=>pref("powerSaver",!state.powerSaver)]].forEach(x=>{const b=action("",x[2],"ux-control");b.append(el("strong","",x[0]),el("small","",x[1]));grid.append(b);});root.append(title,grid);if(state.queue.length)root.append(el("p","ux-sync-state",state.queue.length+" локальных операций ожидают доверенный host; отправка в сеть не выполняется."));root.append(el("p","ux-footnote","Переключатели оболочки не изменяют системные радиомодули, яркость или драйверы."));$(".device")?.insertBefore(root,$(".bottom-nav"));}
  function context(tile){const body=el("div"),id=tile.dataset.app,pinned=state.pinnedApps.includes(id);body.append(action(pinned?"Убрать из избранного":"Закрепить в избранном",()=>{state.pinnedApps=pinned?state.pinnedApps.filter(x=>x!==id):state.pinnedApps.concat(id).slice(-32);enqueue("app.pin",{id,pinned:!pinned});persist();closeSheet();toast("Избранное обновлено");}));body.append(action("Открыть приложение",()=>{closeSheet();tile.click();}));sheet("Действия приложения",body);}
  function install(){const search=$("#app-search");if(search&&!$(".ux-command-trigger"))search.parentElement.append(action("⌘K",palette,"ux-command-trigger"));$$(".app-tile[data-app]").forEach(tile=>{let timer;tile.addEventListener("contextmenu",e=>{e.preventDefault();context(tile);});tile.addEventListener("touchstart",()=>{timer=setTimeout(()=>context(tile),600);},{passive:true});["touchend","touchmove","touchcancel"].forEach(k=>tile.addEventListener(k,()=>clearTimeout(timer),{passive:true}));});document.addEventListener("keydown",e=>{if((e.ctrlKey||e.metaKey)&&(e.key.toLowerCase()==="k"||e.code==="Space")){e.preventDefault();palette();}if(e.key==="Escape")closeSheet();});let start=null;document.addEventListener("pointerdown",e=>{if(e.clientX<18)start={x:e.clientX,y:e.clientY};},{passive:true});document.addEventListener("pointerup",e=>{if(start&&e.clientX-start.x>88&&Math.abs(e.clientY-start.y)<70){const panel=$("#panel");if(panel&&!panel.classList.contains("hidden"))go("apps");else go("home");}start=null;},{passive:true});$$(".nav-item[data-screen]").forEach(n=>n.addEventListener("click",()=>{if(n.dataset.screen!=="panel")previousScreen=n.dataset.screen;}));$("#profile")?.addEventListener("click",palette);$("#theme-toggle")?.addEventListener("click",()=>{state.theme=document.documentElement.dataset.theme||"dark";persist();});$("#settings")?.append((()=>{const box=el("section","ux-settings");box.append(el("h2","","Дополнительные настройки"));const range=el("input");range.type="range";range.min="80";range.max="140";range.value=String(Math.round(state.fontScale*100));range.setAttribute("aria-label","Масштаб интерфейса");range.oninput=()=>{state.fontScale=Number(range.value)/100;apply();};const label=el("label","ux-setting-row","Масштаб интерфейса");label.append(range);box.append(label,action("Экспортировать настройки",exportSettings),action("Импортировать настройки",importSettings));return box;})());}
  document.addEventListener("click",e=>{const tile=e.target.closest(".app-tile[data-app]");if(tile){state.notifications.push({title:"Открыто приложение",detail:tile.dataset.app,group:"APP / "+tile.dataset.app,at:Date.now()});state.notifications=state.notifications.slice(-80);persist();}},true);
  document.addEventListener("offline",()=>toast("Нет сети","Данные остаются локальными"));
  document.addEventListener("online",()=>toast("Сеть восстановлена","Локальная очередь сохранена; host transport не подключён"));
  window.DAKAnthemShellUX=Object.freeze({
    setPreference(key,value){
      if(key==="theme"&&["dark","light"].includes(value)){pref(key,value);return true;}
      if(["reduceMotion","highContrast","oneHand","powerSaver"].includes(key)&&typeof value==="boolean"){pref(key,value);return true;}
      if(key==="fontScale"&&Number.isFinite(value)&&value>=.8&&value<=1.4){pref(key,value);return true;}
      return false;
    },
    getState(){
      return Object.freeze({
        theme:state.theme,reduceMotion:state.reduceMotion,highContrast:state.highContrast,
        oneHand:state.oneHand,powerSaver:state.powerSaver,fontScale:state.fontScale
      });
    }
  });
  install();renderTools();apply();
})();