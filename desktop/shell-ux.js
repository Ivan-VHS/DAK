(() => {
  "use strict";
  const shell=document.getElementById("shell"), dialog=document.getElementById("appDialog"), toast=document.getElementById("toast");
  const KEY="dak.desktop.shell-ux.v1", defaults={version:1,theme:"dark",reducedMotion:false,highContrast:false,dockAutoHide:false,zoom:1,focusUntil:0,profile:"general",pinned:[]};
  const $=q=>(document.querySelector(q)), $$=q=>Array.from(document.querySelectorAll(q));
  let state;try{const v=JSON.parse(localStorage.getItem(KEY)||"null");state=v&&v.version===1?Object.assign({},defaults,v):Object.assign({},defaults);}catch(_){state=Object.assign({},defaults);}
  let lastApp=null,previousApp=null,lastClosed=null,toastTimer=0,focusTimer=0,sheetReturnFocus=null;
  const save=()=>{try{localStorage.setItem(KEY,JSON.stringify(state));}catch(_){}};
  const el=(tag,cls,text)=>{const n=document.createElement(tag);if(cls)n.className=cls;if(text!==undefined)n.textContent=text;return n;};
  function notify(text,undo){if(!toast)return;toast.replaceChildren();toast.append(el("span","",text));if(undo){const b=el("button","ux-undo","Отменить");b.onclick=()=>{undo();toast.classList.remove("visible");notify("Действие отменено");};toast.append(b);}toast.classList.add("visible");clearTimeout(toastTimer);toastTimer=setTimeout(()=>toast.classList.remove("visible"),4200);}
  function apply() {
    shell.dataset.theme=contract.themeFor(state,new Date());
    shell.dataset.themeMode=state.theme;
    shell.dataset.layout=state.layout;
    shell.dataset.density=state.density;
    shell.dataset.reducedMotion=String(state.reducedMotion);
    shell.dataset.highContrast=String(state.highContrast);
    shell.dataset.autoHideDock=String(state.dockAutoHide);
    shell.dataset.focusMode=String(state.focusUntil>Date.now());
    shell.style.setProperty("--ux-shell-zoom",String(state.zoom));
    $$('[data-toggle="dark"]').forEach(button=>{
      const enabled=shell.dataset.theme==="dark";
      button.classList.toggle("selected",enabled);
      button.setAttribute("aria-pressed",String(enabled));
      const note=button.querySelector("small");
      if(note)note.textContent=enabled?"Тёмная тема":"Светлая тема";
    });
    $$('[data-toggle="motion"]').forEach(button=>{
      button.classList.toggle("selected",state.reducedMotion);
      button.setAttribute("aria-pressed",String(state.reducedMotion));
    });
    clearTimeout(focusTimer);
    if(state.focusUntil>Date.now()){
      focusTimer=setTimeout(()=>{
        state.focusUntil=0;
        apply();
        renderTools();
        notify("Режим фокуса завершён");
      },Math.min(state.focusUntil-Date.now(),2147483000));
    } else {
      state.focusUntil=0;
    }
    save();
  }
  function button(label,run,cls){const b=el("button",cls||"ux-action",label);b.type="button";b.onclick=run;return b;}
  function sheet(title,body){
    closeSheet();
    sheetReturnFocus=document.activeElement;
    const overlay=el("div","ux-overlay"),panel=el("section","ux-sheet"),head=el("header","ux-sheet-head"),wrap=el("div");
    const heading=el("h2","",title);
    heading.id="dak-shell-sheet-title";
    wrap.append(el("small","","DAK / MORA SHELL"),heading);
    panel.setAttribute("role","dialog");
    panel.setAttribute("aria-modal","true");
    panel.setAttribute("aria-labelledby",heading.id);
    panel.tabIndex=-1;
    const close=button("×",closeSheet,"ux-close");
    close.setAttribute("aria-label","Закрыть окно");
    head.append(wrap,close);
    const content=el("div","ux-sheet-body");
    content.append(body);
    panel.append(head,content);
    overlay.append(panel);
    document.body.append(overlay);
    overlay.addEventListener("keydown",event=>{
      if(event.key!=="Tab")return;
      const nodes=Array.from(panel.querySelectorAll('a[href],button:not([disabled]),input:not([disabled]),select:not([disabled]),textarea:not([disabled]),[tabindex]:not([tabindex="-1"])'));
      if(!nodes.length){event.preventDefault();panel.focus();return;}
      const first=nodes[0],last=nodes[nodes.length-1];
      if(event.shiftKey&&document.activeElement===first){event.preventDefault();last.focus();}
      else if(!event.shiftKey&&document.activeElement===last){event.preventDefault();first.focus();}
    });
    overlay.onclick=e=>{if(e.target===overlay)closeSheet();};
    const initial=panel.querySelector("input,button")||panel;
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
  function setPref(key,value){const old=state[key];state[key]=value;apply();renderTools();notify("Настройка сохранена",()=>{state[key]=old;apply();renderTools();});}
  function focus(minutes){state.focusUntil=Date.now()+minutes*60000;apply();renderTools();notify("Фокус включён на "+minutes+" минут");}
  const appNames=()=>$$("[data-app]").map(n=>({name:n.dataset.app,description:n.dataset.description||"",run:()=>n.click()})).filter((v,i,a)=>v.name&&a.findIndex(x=>x.name===v.name)===i);
  const actions=[["Обзор","home workspace",()=>$$("[data-app='Обзор']")[0]?.click()],["Настройки","settings preferences",()=>$$("[data-app='Настройки']")[0]?.click()],["Светлая / тёмная тема","appearance theme",()=>setPref("theme",state.theme==="dark"?"light":"dark")],["Уменьшить анимацию","accessibility motion",()=>setPref("reducedMotion",!state.reducedMotion)],["Высокая контрастность","contrast visibility",()=>setPref("highContrast",!state.highContrast)],["Автоскрытие дока","dock hide",()=>setPref("dockAutoHide",!state.dockAutoHide)],["Фокус на 30 минут","quiet dnd",()=>focus(30)],["Экспорт настроек","backup profile",exportSettings],["Импорт настроек","restore backup",importSettings]];
  function palette(){
    const body=el("div"),input=el("input","ux-search");
    input.type="search";
    input.placeholder="Приложение, команда, настройка или синоним";
    input.setAttribute("aria-label","Командная палитра");
    input.setAttribute("aria-controls","ux-command-results");
    const results=el("div","ux-results");
    results.id="ux-command-results";
    results.setAttribute("role","group");
    results.setAttribute("aria-label","Результаты командной палитры");
    results.setAttribute("aria-live","polite");
    let rows=[];
    function run(index){
      const item=rows[index];
      if(!item)return;
      closeSheet();
      item[2]();
    }
    function focusResult(index){
      const target=results.querySelector('[data-command-index="'+index+'"]');
      if(target)target.focus();
    }
    function draw(){
      results.replaceChildren();
      const q=input.value.toLowerCase().trim();
      rows=actions.filter(x=>(x[0]+" "+x[1]).toLowerCase().includes(q));
      appNames().forEach(a=>{
        if((a.name+" "+a.description).toLowerCase().includes(q))rows.push(["Открыть "+a.name,"app",a.run]);
      });
      rows=rows.slice(0,20);
      rows.forEach((x,index)=>{
        const item=button(x[0],()=>run(index));
        item.dataset.commandIndex=String(index);
        item.setAttribute("aria-keyshortcuts","Enter");
        results.append(item);
      });
      if(!rows.length)results.append(el("p","ux-empty","Нет совпадений. Попробуйте синоним или название приложения."));
    }
    input.oninput=draw;
    input.onkeydown=e=>{
      if(e.key==="ArrowDown"&&rows.length){e.preventDefault();focusResult(0);}
      if(e.key==="Enter"&&rows.length){e.preventDefault();run(0);}
    };
    results.addEventListener("keydown",e=>{
      const item=e.target.closest("[data-command-index]");
      if(!item)return;
      const index=Number(item.dataset.commandIndex);
      if(e.key==="ArrowDown"){e.preventDefault();focusResult(Math.min(index+1,rows.length-1));}
      else if(e.key==="ArrowUp"){e.preventDefault();if(index===0)input.focus();else focusResult(index-1);}
      else if(e.key==="Home"){e.preventDefault();focusResult(0);}
      else if(e.key==="End"){e.preventDefault();focusResult(rows.length-1);}
      else if(e.key==="Escape"){e.preventDefault();e.stopPropagation();input.focus();}
    });
    draw();
    body.append(input,results);
    sheet("Командная палитра",body);
    input.focus();
  }
  function exportSettings(){const payload={contract:"dak.mora.preferences.v1",exportedAt:new Date().toISOString(),preferences:{theme:state.theme,reducedMotion:state.reducedMotion,highContrast:state.highContrast,dockAutoHide:state.dockAutoHide,zoom:state.zoom,profile:state.profile,pinned:state.pinned}};const url=URL.createObjectURL(new Blob([JSON.stringify(payload,null,2)],{type:"application/json"}));const a=el("a");a.href=url;a.download="dak-mora-settings.json";a.click();URL.revokeObjectURL(url);notify("Резервная копия настроек создана");}
  function importSettings(){const f=el("input");f.type="file";f.accept="application/json";f.onchange=async()=>{const file=f.files&&f.files[0];if(!file||file.size>65536){notify("Импорт отклонён: максимум 64 КиБ");return;}try{const d=JSON.parse(await file.text()),p=d.preferences;if(d.contract!=="dak.mora.preferences.v1"||!p||!["dark","light"].includes(p.theme)||!Number.isFinite(p.zoom)||p.zoom<.8||p.zoom>1.4)throw Error();["reducedMotion","highContrast","dockAutoHide"].forEach(k=>{if(typeof p[k]!=="boolean")throw Error();});state.theme=p.theme;state.zoom=p.zoom;state.reducedMotion=p.reducedMotion;state.highContrast=p.highContrast;state.dockAutoHide=p.dockAutoHide;state.profile=["general","code","media","reading","meetings"].includes(p.profile)?p.profile:"general";state.pinned=Array.isArray(p.pinned)&&p.pinned.length<=24&&p.pinned.every(x=>typeof x==="string"&&x.length<=80)?p.pinned:[];apply();renderTools();notify("Настройки импортированы");}catch(_){notify("Импорт отклонён: файл не прошёл проверку");}};f.click();}
  function context(target){const body=el("div"),name=target.dataset.app,description=target.dataset.description||"";body.append(button("Открыть "+name,()=>{closeSheet();target.click();}));body.append(button(state.pinned.includes(name)?"Открепить":"Закрепить в быстрых действиях",()=>{state.pinned=state.pinned.includes(name)?state.pinned.filter(x=>x!==name):state.pinned.concat(name).slice(-24);save();renderTools();closeSheet();notify("Быстрые действия обновлены");}));if(description)body.append(el("p","ux-muted",description));sheet("Контекстные действия",body);}
  function renderTools(){let old=$("#ux-desktop-tools");if(old)old.remove();const root=el("section","ux-desktop-tools");root.id="ux-desktop-tools";const head=el("div","ux-tools-head");head.append(el("strong","","БЫСТРЫЕ ДЕЙСТВИЯ"),button("Ctrl K · Команды",palette,"ux-quiet"));const grid=el("div","ux-tools-grid");const themeLabel=state.theme==="auto"?"Авто · "+(shell.dataset.theme==="light"?"день":"ночь"):state.theme==="dark"?"Тёмная":"Светлая";[["Вид",({bento:"Bento",feed:"Лента",kanban:"Канбан",table:"Таблица"})[state.layout],layoutPicker],["Плотность",({comfortable:"Комфорт",compact:"Компакт",presentation:"Презентация"})[state.density],densityPicker],["Тема",themeLabel,themePicker],["Контраст",state.highContrast?"Высокий":"Обычный",()=>setPref("highContrast",!state.highContrast)],["Фокус",state.focusUntil>Date.now()?"Включён":"Выключен",()=>state.focusUntil>Date.now()?(state.focusUntil=0,apply(),renderTools(),notify("Тихий холст выключен")):focus(30)],["Reduce Motion",state.reducedMotion?"Включено":"Выключено",()=>setPref("reducedMotion",!state.reducedMotion)],["Профиль",state.profile,profilePicker],["Масштаб",Math.round(state.zoom*100)+"%",()=>setPref("zoom",state.zoom>=1.25?0.9:Math.round((state.zoom+0.1)*10)/10)],["Экспорт","Настройки JSON",exportSettings]].forEach(x=>{const b=button("",x[2],"ux-tool");b.append(el("strong","",x[0]),el("small","",x[1]));grid.append(b);});root.append(head,grid);if(state.pinned.length){const pins=el("div","ux-pinned");pins.append(el("small","ux-muted","ЗАКРЕПЛЁННЫЕ ПРИЛОЖЕНИЯ"));const pinGrid=el("div","ux-pinned-grid");state.pinned.forEach(name=>{const target=$$("[data-app]").find(n=>n.dataset.app===name);if(target)pinGrid.append(button(name,()=>target.click(),"ux-pin"));});pins.append(pinGrid);root.append(pins);}$(".workspace")?.prepend(root);}
  function profilePicker(){const body=el("div");[["general","Обычный"],["code","Разработка"],["media","Медиа"],["reading","Чтение"],["presentation","Презентация"]].forEach(p=>body.append(button(p[1],()=>{Object.assign(state,contract.profilePreset(p[0]));state.profile=p[0];apply();renderTools();closeSheet();notify("Профиль выбран: "+p[1]);})));sheet("Профиль рабочего пространства",body);}
  function layoutPicker(){const body=el("div");[["bento","Bento-сетка"],["feed","Лента"],["kanban","Канбан"],["table","Компактная таблица"]].forEach(p=>body.append(button(p[1],()=>{setPref("layout",p[0]);closeSheet();})));sheet("Компоновка рабочего пространства",body);}
  function densityPicker(){const body=el("div");[["comfortable","Комфортная"],["compact","Компактная"],["presentation","Презентационная"]].forEach(p=>body.append(button(p[1],()=>{setPref("density",p[0]);closeSheet();})));sheet("Плотность интерфейса",body);}
  function themePicker(){const body=el("div");[["dark","Тёмная"],["light","Светлая"],["auto","По расписанию"]].forEach(p=>body.append(button(p[1],()=>{setPref("theme",p[0]);if(p[0]!=="auto")closeSheet();else drawSchedule();})));let schedule;function timeControl(title,key){const label=el("label","ux-time-label",title),input=el("input","ux-time");input.type="time";input.value=state[key];input.setAttribute("aria-label",title);input.onchange=()=>setPref(key,input.value);label.append(input);schedule.append(label);}function drawSchedule(){schedule=el("div","ux-schedule");timeControl("Светлая тема с","dayStart");timeControl("Тёмная тема с","nightStart");schedule.append(el("p","ux-muted","Используются локальные часы устройства. Расписание влияет только на оформление оболочки."));body.append(schedule);}if(state.theme==="auto")drawSchedule();sheet("Тема и расписание",body);}
  function settingsSheet(){const body=el("div");body.append(button("Тема и расписание",themePicker),button("Компоновка",layoutPicker),button("Плотность",densityPicker),button("Профиль рабочего пространства",profilePicker),button(state.highContrast?"Отключить высокий контраст":"Включить высокий контраст",()=>{setPref("highContrast",!state.highContrast);closeSheet();}),button(state.reducedMotion?"Отключить Reduce Motion":"Включить Reduce Motion",()=>{setPref("reducedMotion",!state.reducedMotion);closeSheet();}),button("Экспортировать настройки",()=>{closeSheet();exportSettings();}),button("Импортировать настройки",()=>{closeSheet();importSettings();}));sheet("Настройки оболочки",body);}

  function installUndo(){if(!dialog)return;dialog.addEventListener("close",()=>{const name=$("#dialogTitle")?.textContent||"",description=$("#dialogDescription")?.textContent||"";if(!name||name==="Обзор")return;const closed={name,description,id:lastApp};lastClosed=closed;notify("Окно "+name+" закрыто",()=>{const target=$("[data-app]").find(n=>n.dataset.app===closed.id);if(target)target.click();else notify("Приложение больше недоступно");});});}
  function install(){apply();renderTools();document.addEventListener("keydown",e=>{if((e.ctrlKey||e.metaKey)&&e.code==="Space"){e.preventDefault();palette();}if((e.ctrlKey||e.metaKey)&&e.key.toLowerCase()==="tab"&&previousApp){e.preventDefault();const target=previousApp;previousApp=lastApp;lastApp=target;$("[data-app]").find(n=>n.dataset.app===target)?.click();}if((e.ctrlKey||e.metaKey)&&e.key.toLowerCase()==="z"&&lastClosed){const c=lastClosed;lastClosed=null;$$("[data-app]").find(n=>n.dataset.app===c.name)?.click();notify("Окно восстановлено");}});document.addEventListener("contextmenu",e=>{const target=e.target.closest("[data-app]");if(target){e.preventDefault();context(target);}});let hotCorner=false;document.addEventListener("pointermove",e=>{shell.dataset.dockReveal=String(e.clientY>=window.innerHeight-30);const hit=e.clientX<=3&&e.clientY<=3;if(hit&&!hotCorner){hotCorner=true;palette();}else if(!hit)hotCorner=false;},{passive:true});document.addEventListener("click",e=>{const target=e.target.closest("[data-app]");if(target){const next=target.dataset.app;if(next&&next!==lastApp){previousApp=lastApp;lastApp=next;}}});$("#notificationsTrigger")?.addEventListener("contextmenu",e=>{e.preventDefault();const panel=$("#notificationsPanel");const items=panel?Array.from(panel.querySelectorAll(".notification-row")):[];items.forEach(n=>n.hidden=true);notify("Уведомления скрыты в этой сессии");});const clear=$("#clearNotifications"),list=$(".notification-list");clear?.addEventListener("click",()=>{const old=list?list.innerHTML:"";setTimeout(()=>notify("Уведомления очищены",()=>{if(list)list.innerHTML=old;}),0);},true);installUndo();}
  window.DAKShellUX=Object.freeze({openPalette:palette});
  install();
})();