(() => {
  "use strict";
  const shell=document.getElementById("shell");
  const workspace=shell&&shell.querySelector(".workspace");
  const topbar=shell&&shell.querySelector(".topbar");
  if(!shell||!workspace||!topbar)return;

  const STORAGE="dak.mora.desktop.v1";
  const TASKS="dak.mora.desktop.tasks.v1";
  const wallpapers=[
    ["mora-expedition","Экспедиция за горизонтом","00-mora-expedition.svg"],
    ["quiet-orbit","Тихая орбита","01-quiet-orbit.svg"],
    ["soft-eclipse","Мягкое затмение","02-soft-eclipse.svg"],
    ["asteroid-survey","Карта астероидов","03-asteroid-survey.svg"],
    ["deep-field","Глубокое поле","04-deep-field.svg"],
    ["monolith-geometry","Геометрия монолита","05-monolith-geometry.svg"],
    ["lunar-contours","Лунные контуры","06-lunar-contours.svg"],
    ["binary-horizon","Двойной горизонт","07-binary-horizon.svg"],
    ["navigation-mesh","Навигационная сетка","08-navigation-mesh.svg"],
    ["signal-circuit","Тихая схема","09-signal-circuit.svg"],
    ["nebula-drift","Туманность","10-nebula-drift.svg"],
    ["solar-compass","Солнечный компас","11-solar-compass.svg"],
    ["dark-matter","Тёмная материя","12-dark-matter.svg"]
  ];
  const apps=[
    {name:"Файлы",note:"Локальные документы",symbol:"▤",category:"Работа"},
    {name:"Reaper",note:"Язык и Studio",symbol:"⌘",category:"Разработка"},
    {name:"Pytyliki",note:"Processor Lab",symbol:"◫",category:"Разработка"},
    {name:"OPlague",note:"Устройства и драйверы",symbol:"◈",category:"Разработка"},
    {name:"VentuSample",note:"Аудио и сэмплы",symbol:"♫",category:"Медиа"},
    {name:"Новости",note:"Вечерний курьер",symbol:"▥",category:"Медиа"},
    {name:"Kaskad",note:"Математическая среда",symbol:"∑",category:"Разработка"},
    {name:"MEMENTO",note:"Задачи и заметки",symbol:"◷",category:"Работа"},
    {name:"SAM",note:"GitHub Gatehouse",symbol:"⌁",category:"Разработка"},
    {name:"Kungen",note:"Учебная среда",symbol:"✳",category:"Работа"},
    {name:"Illidia",note:"Игровая библиотека",symbol:"♜",category:"Медиа"},
    {name:"Система",note:"Инструменты DAK",symbol:"⚙",category:"Система"},
    {name:"Настройки",note:"Тема и поведение",symbol:"◉",category:"Система"},
    {name:"Приложения",note:"Каталог DAK",symbol:"▦",category:"Система"},
    {name:"Unify",note:"Профили и службы",symbol:"⛭",category:"Система"}
  ];
  let state=loadState();
  let tasks=loadTasks();
  let activeCategory="Работа";
  let calendarMonth=new Date();
  calendarMonth.setDate(1);

  function loadState(){
    try{
      const saved=JSON.parse(localStorage.getItem(STORAGE)||"null");
      return {
        wallpaper:wallpapers.some(w=>w[0]===saved?.wallpaper)?saved.wallpaper:"mora-expedition",
        space:Number.isInteger(saved?.space)&&saved.space>=1&&saved.space<=3?saved.space:1
      };
    }catch(_){return {wallpaper:"mora-expedition",space:1};}
  }
  function saveState(){try{localStorage.setItem(STORAGE,JSON.stringify(state));}catch(_){}}
  function loadTasks(){
    try{
      const saved=JSON.parse(localStorage.getItem(TASKS)||"[]");
      if(!Array.isArray(saved))return [];
      return saved.filter(x=>x&&typeof x.text==="string").slice(0,30).map(x=>({id:String(x.id||""),text:x.text.slice(0,120),done:Boolean(x.done)}));
    }catch(_){return [];}
  }
  function saveTasks(){try{localStorage.setItem(TASKS,JSON.stringify(tasks));}catch(_){notify("Локальное хранилище недоступно");}}
  const stage=document.createElement("section");
  stage.className="mora-stage";
  stage.id="moraDesktopStage";
  stage.setAttribute("aria-label","Рабочий стол MORA");
  stage.innerHTML=`
    <div class="mora-backdrop" aria-hidden="true"></div><div class="mora-atmosphere" aria-hidden="true"></div>
    <div class="mora-canvas-label"><i></i> DAK / MORA <span>·</span> PERSONAL WORKSPACE</div>
    <div class="mora-desktop-icons" id="moraDesktopIcons" aria-label="Ярлыки рабочего стола"></div>
    <aside class="mora-widget-rail" aria-label="Виджеты рабочего пространства">
      <section class="mora-widget" aria-labelledby="moraClockTitle">
        <div class="mora-widget-head"><h2 class="mora-widget-title" id="moraClockTitle"><span>◷</span>Локальное время</h2><span class="mora-widget-kicker">EUROPE / KYIV</span></div>
        <div class="mora-clock-row"><div><p class="mora-clock" id="moraClock">--:--</p><p class="mora-clock-date" id="moraClockDate">Дата</p></div><span class="mora-clock-zone">КИЕВ</span></div>
      </section>
      <section class="mora-widget" aria-labelledby="moraSystemTitle">
        <div class="mora-widget-head"><h2 class="mora-widget-title" id="moraSystemTitle"><span>◈</span>Среда DAK</h2><span class="mora-widget-kicker">HOST PREVIEW</span></div>
        <div class="mora-status-grid">
          <div class="mora-status-cell"><small>ОКНО</small><strong id="moraViewport">—</strong></div>
          <div class="mora-status-cell"><small>МАСШТАБ</small><strong id="moraScale">—</strong></div>
          <div class="mora-status-cell"><small>СЕССИЯ</small><strong>LOCAL UI</strong></div>
          <div class="mora-status-cell"><small>ЯДРО</small><strong>NOT ATTACHED</strong></div>
        </div>
        <p class="mora-kernel-note"><i></i><span>Это визуальная оболочка-предпросмотр. Показатели CPU/RAM и состояние kernel compositor здесь не имитируются.</span></p>
      </section>
      <section class="mora-widget" aria-labelledby="moraTasksTitle">
        <div class="mora-widget-head"><h2 class="mora-widget-title" id="moraTasksTitle"><span>✓</span>Мои задачи</h2><button class="mora-task-add" id="moraTaskAdd" type="button" aria-label="Добавить задачу">＋</button></div>
        <div class="mora-task-list" id="moraTaskList"></div>
      </section>
      <section class="mora-widget" aria-labelledby="moraCalendarTitle">
        <div class="mora-calendar-head"><h2 class="mora-widget-title" id="moraCalendarTitle"><span>▦</span>Календарь</h2><div class="mora-calendar-controls"><button type="button" id="moraMonthPrev" aria-label="Предыдущий месяц">‹</button><button type="button" id="moraMonthNext" aria-label="Следующий месяц">›</button></div></div>
        <div class="mora-calendar-month" id="moraCalendarMonth"></div>
        <div class="mora-calendar-grid" id="moraCalendarGrid"></div>
        <div class="mora-calendar-foot"><span>Локальный календарный вид</span><span id="moraCalendarToday"></span></div>
      </section>
    </aside>
    <button class="mora-wallpaper-button" id="moraWallpaperToggle" type="button"><span>✧</span> Обои и атмосфера</button>
    <section class="mora-wallpaper-popover" id="moraWallpaperPopover" aria-label="Выбор обоев" hidden>
      <div class="mora-wallpaper-head"><strong>Коллекция MORA · 13 сцен</strong><button type="button" id="moraWallpaperClose" aria-label="Закрыть">×</button></div>
      <div class="mora-wallpaper-grid" id="moraWallpaperGrid"></div>
    </section>
    <section class="mora-launcher" id="moraLauncher" aria-label="Меню приложений" hidden>
      <nav class="mora-launcher-nav" id="moraLauncherCategories"></nav>
      <div class="mora-launcher-list"><h3 id="moraLauncherHeading">Приложения</h3><input class="mora-launcher-search" id="moraLauncherSearch" type="search" placeholder="Найти приложение…" aria-label="Поиск приложений"><div id="moraLauncherApps"></div></div>
    </section>
    <div class="mora-dock-zone">
      <nav class="mora-dock" aria-label="Избранные приложения">
        <button type="button" class="mora-dock-button mora-dock-home" id="moraLauncherButton" aria-label="Открыть меню" title="Меню приложений">◉</button>
        <span class="mora-dock-separator"></span>
        <button type="button" class="mora-dock-button" data-mora-app="Файлы" title="Файлы" aria-label="Файлы">▤<small></small></button>
        <button type="button" class="mora-dock-button" data-mora-app="Reaper" title="Reaper" aria-label="Reaper">⌘<small></small></button>
        <button type="button" class="mora-dock-button" data-mora-app="Pytyliki" title="Pytyliki" aria-label="Pytyliki">◫<small></small></button>
        <button type="button" class="mora-dock-button" data-mora-app="VentuSample" title="VentuSample" aria-label="VentuSample">♫<small></small></button>
        <button type="button" class="mora-dock-button" data-mora-app="Kaskad" title="Kaskad" aria-label="Kaskad">∑<small></small></button>
        <button type="button" class="mora-dock-button" id="moraSearchButton" title="Поиск" aria-label="Поиск">⌕</button>
      </nav>
      <div class="mora-space-switcher" aria-label="Предпросмотр рабочих пространств">
        <button class="mora-space-button" type="button" data-mora-space="1" aria-pressed="true">1</button>
        <button class="mora-space-button" type="button" data-mora-space="2" aria-pressed="false">2</button>
        <button class="mora-space-button" type="button" data-mora-space="3" aria-pressed="false">3</button>
      </div>
    </div>
    <div class="mora-toast" id="moraToast" role="status" aria-live="polite"></div>`;
  workspace.prepend(stage);

  const tabs=document.createElement("nav");
  tabs.className="mora-top-tabs";tabs.setAttribute("aria-label","Разделы рабочего стола");
  tabs.innerHTML='<button class="mora-top-tab" type="button" data-mora-tab="desktop" aria-current="page">Рабочий стол</button><button class="mora-top-tab" type="button" data-mora-tab="spaces">Пространства</button><button class="mora-top-tab" type="button" data-mora-tab="apps">Приложения</button>';
  const topActions=topbar.querySelector(".top-actions");
  if(topActions)topbar.insertBefore(tabs,topActions);else topbar.append(tabs);

  const iconHost=stage.querySelector("#moraDesktopIcons");
  const shortcuts=[["Файлы","Документы и папки","▤","gold"],["Reaper","Язык и Studio","⌘"],["Illidia","Игровая библиотека","♜"],["Pytyliki","Processor Lab","◫"],["VentuSample","Sample Workshop","♫"],["Kaskad","K3 Research","∑"]];
  shortcuts.forEach(([name,note,symbol,accent])=>{
    const b=document.createElement("button");b.type="button";b.className="mora-shortcut";b.dataset.moraApp=name;
    if(accent)b.dataset.accent=accent;
    const mark=document.createElement("span");mark.className="mora-shortcut-icon";mark.textContent=symbol;
    const label=document.createElement("span");label.className="mora-shortcut-label";label.textContent=name;
    const small=document.createElement("small");small.className="mora-shortcut-note";small.textContent=note;
    b.append(mark,label,small);iconHost.append(b);
  });

  const categoryHost=stage.querySelector("#moraLauncherCategories");
  const categories=[["Работа","▤"],["Разработка","⌘"],["Медиа","♫"],["Система","⚙"]];
  categories.forEach(([name,symbol])=>{
    const b=document.createElement("button");b.type="button";b.className="mora-launcher-category";b.dataset.moraCategory=name;
    b.setAttribute("aria-pressed",String(name===activeCategory));b.innerHTML='<span></span><span></span>';
    b.children[0].textContent=symbol;b.children[1].textContent=name;categoryHost.append(b);
  });
  function renderLauncher(){
    const list=stage.querySelector("#moraLauncherApps"),heading=stage.querySelector("#moraLauncherHeading");
    const query=stage.querySelector("#moraLauncherSearch").value.trim().toLocaleLowerCase("ru");
    heading.textContent=activeCategory;
    list.replaceChildren();
    apps.filter(a=>a.category===activeCategory&&(!query||a.name.toLocaleLowerCase("ru").includes(query)||a.note.toLocaleLowerCase("ru").includes(query))).forEach(a=>{
      const b=document.createElement("button");b.type="button";b.className="mora-launcher-app";b.dataset.moraApp=a.name;
      const mark=document.createElement("span");mark.textContent=a.symbol;
      const copy=document.createElement("span"),strong=document.createElement("b"),note=document.createElement("small");
      strong.textContent=a.name;note.textContent=a.note;copy.append(strong,note);b.append(mark,copy);list.append(b);
    });
    categoryHost.querySelectorAll("[data-mora-category]").forEach(b=>b.setAttribute("aria-pressed",String(b.dataset.moraCategory===activeCategory)));
  }
  function toggleLauncher(force){
    const panel=stage.querySelector("#moraLauncher");
    const open=typeof force==="boolean"?force:panel.hidden;
    panel.hidden=!open;
    if(open){stage.querySelector("#moraWallpaperPopover").hidden=true;stage.querySelector("#moraLauncherSearch").focus();renderLauncher();}
  }
  function notify(message){
    const node=stage.querySelector("#moraToast");node.textContent=message;node.classList.add("is-visible");
    clearTimeout(notify.timer);notify.timer=setTimeout(()=>node.classList.remove("is-visible"),2600);
  }
  function launchApp(name){
    const candidates=Array.from(document.querySelectorAll("[data-app]"));
    const target=candidates.find(node=>node.dataset.app===name&&!stage.contains(node));
    if(!target){notify("Для «"+name+"» не найдена точка запуска");return;}
    stage.querySelector("#moraLauncher").hidden=true;
    stage.querySelector("#moraWallpaperPopover").hidden=true;
    target.click();
  }
  function applyWallpaper(id){
    const wallpaper=wallpapers.find(item=>item[0]===id);if(!wallpaper)return;
    state.wallpaper=id;saveState();
    stage.style.setProperty("--mora-wallpaper-image",'url("wallpapers/'+wallpaper[2]+'")');
    stage.querySelector("#moraWallpaperGrid").querySelectorAll("button").forEach(b=>b.setAttribute("aria-pressed",String(b.dataset.wallpaper===id)));
    notify("Обои: "+wallpaper[1]);
  }
  const wallpaperGrid=stage.querySelector("#moraWallpaperGrid");
  wallpapers.forEach(([id,name,file])=>{
    const b=document.createElement("button");b.type="button";b.className="mora-wallpaper-choice";b.dataset.wallpaper=id;b.setAttribute("aria-pressed",String(id===state.wallpaper));
    const thumb=document.createElement("span");thumb.className="mora-wallpaper-thumb";thumb.style.backgroundImage='url("wallpapers/'+file+'")';
    const label=document.createElement("small");label.textContent=name;b.append(thumb,label);wallpaperGrid.append(b);
  });
  applyWallpaper(state.wallpaper);

  function renderTasks(){
    const list=stage.querySelector("#moraTaskList");list.replaceChildren();
    if(!tasks.length){const empty=document.createElement("p");empty.className="mora-task-empty";empty.textContent="Здесь будут ваши локальные задачи. Нажмите +, чтобы добавить первую.";list.append(empty);return;}
    tasks.forEach(task=>{
      const row=document.createElement("div");row.className="mora-task-row";row.dataset.done=String(task.done);
      const check=document.createElement("button");check.type="button";check.className="mora-task-check";check.setAttribute("aria-pressed",String(task.done));check.setAttribute("aria-label",task.done?"Вернуть задачу":"Отметить выполненной");check.textContent=task.done?"✓":"";
      check.addEventListener("click",()=>{task.done=!task.done;saveTasks();renderTasks();});
      const text=document.createElement("span");text.className="mora-task-text";text.textContent=task.text;
      row.append(check,text);list.append(row);
    });
  }
  stage.querySelector("#moraTaskAdd").addEventListener("click",()=>{
    const text=window.prompt("Новая задача для этого рабочего пространства:");
    if(typeof text!=="string"||!text.trim())return;
    if(tasks.length>=30){notify("Достигнут лимит 30 локальных задач");return;}
    tasks.push({id:Date.now().toString(36),text:text.trim().slice(0,120),done:false});saveTasks();renderTasks();
  });
  renderTasks();

  function updateClock(){
    const now=new Date();
    const time=new Intl.DateTimeFormat("ru-RU",{timeZone:"Europe/Kyiv",hour:"2-digit",minute:"2-digit",hourCycle:"h23"}).format(now);
    const date=new Intl.DateTimeFormat("ru-RU",{timeZone:"Europe/Kyiv",weekday:"long",day:"numeric",month:"long",year:"numeric"}).format(now);
    stage.querySelector("#moraClock").textContent=time;
    stage.querySelector("#moraClockDate").textContent=date;
    stage.querySelector("#moraCalendarToday").textContent=new Intl.DateTimeFormat("ru-RU",{timeZone:"Europe/Kyiv",day:"2-digit",month:"short"}).format(now);
    stage.querySelector("#moraViewport").textContent=window.innerWidth+" × "+window.innerHeight;
    stage.querySelector("#moraScale").textContent=(window.devicePixelRatio||1).toFixed(2)+"× DPR";
  }
  updateClock();setInterval(updateClock,15000);
  window.addEventListener("resize",updateClock,{passive:true});

  function renderCalendar(){
    const month=stage.querySelector("#moraCalendarMonth"),grid=stage.querySelector("#moraCalendarGrid");
    const year=calendarMonth.getFullYear(),m=calendarMonth.getMonth();
    month.textContent=new Intl.DateTimeFormat("ru-RU",{month:"long",year:"numeric"}).format(calendarMonth);
    grid.replaceChildren();
    ["Пн","Вт","Ср","Чт","Пт","Сб","Вс"].forEach(day=>{const el=document.createElement("span");el.className="mora-calendar-weekday";el.textContent=day;grid.append(el);});
    const first=new Date(year,m,1),offset=(first.getDay()+6)%7,start=new Date(year,m,1-offset);
    const today=new Date();
    for(let i=0;i<42;i++){
      const day=new Date(start);day.setDate(start.getDate()+i);
      const b=document.createElement("button");b.type="button";b.className="mora-calendar-day";b.textContent=String(day.getDate());
      if(day.getMonth()!==m)b.classList.add("is-outside");
      if(day.getFullYear()===today.getFullYear()&&day.getMonth()===today.getMonth()&&day.getDate()===today.getDate())b.classList.add("is-today");
      b.setAttribute("aria-label",new Intl.DateTimeFormat("ru-RU",{dateStyle:"full"}).format(day));b.addEventListener("click",()=>notify(new Intl.DateTimeFormat("ru-RU",{dateStyle:"full"}).format(day)));
      grid.append(b);
    }
  }
  stage.querySelector("#moraMonthPrev").addEventListener("click",()=>{calendarMonth.setMonth(calendarMonth.getMonth()-1);renderCalendar();});
  stage.querySelector("#moraMonthNext").addEventListener("click",()=>{calendarMonth.setMonth(calendarMonth.getMonth()+1);renderCalendar();});
  renderCalendar();

  stage.querySelector("#moraLauncherButton").addEventListener("click",()=>toggleLauncher());
  stage.querySelector("#moraWallpaperToggle").addEventListener("click",()=>{
    const panel=stage.querySelector("#moraWallpaperPopover");panel.hidden=!panel.hidden;stage.querySelector("#moraLauncher").hidden=true;
  });
  stage.querySelector("#moraWallpaperClose").addEventListener("click",()=>stage.querySelector("#moraWallpaperPopover").hidden=true);
  wallpaperGrid.addEventListener("click",event=>{const choice=event.target.closest("[data-wallpaper]");if(choice)applyWallpaper(choice.dataset.wallpaper);});
  categoryHost.addEventListener("click",event=>{const button=event.target.closest("[data-mora-category]");if(button){activeCategory=button.dataset.moraCategory;renderLauncher();}});
  stage.querySelector("#moraLauncherSearch").addEventListener("input",renderLauncher);
  stage.addEventListener("click",event=>{
    const appButton=event.target.closest("[data-mora-app]");
    if(appButton){launchApp(appButton.dataset.moraApp);return;}
    const space=event.target.closest("[data-mora-space]");
    if(space){state.space=Number(space.dataset.moraSpace);saveState();renderSpaces();notify("Рабочее пространство "+state.space+" · локальный UI preview");return;}
  });
  function renderSpaces(){
    stage.querySelectorAll("[data-mora-space]").forEach(b=>b.setAttribute("aria-pressed",String(Number(b.dataset.moraSpace)===state.space)));
  }
  renderSpaces();
  stage.querySelector("#moraSearchButton").addEventListener("click",()=>document.getElementById("searchTrigger")?.click());
  tabs.addEventListener("click",event=>{
    const tab=event.target.closest("[data-mora-tab]");if(!tab)return;
    tabs.querySelectorAll("[data-mora-tab]").forEach(b=>b.setAttribute("aria-current",String(b===tab)?"page":"false"));
    if(tab.dataset.moraTab==="apps")toggleLauncher(true);
    else if(tab.dataset.moraTab==="spaces"){toggleLauncher(false);notify("Выберите пространство 1, 2 или 3 в доке · режим предпросмотра");}
    else toggleLauncher(false);
  });
  document.addEventListener("click",event=>{
    if(!stage.contains(event.target)&&!tabs.contains(event.target)){
      stage.querySelector("#moraLauncher").hidden=true;stage.querySelector("#moraWallpaperPopover").hidden=true;
    }
  });
  document.addEventListener("keydown",event=>{
    if(event.key==="Escape"){toggleLauncher(false);stage.querySelector("#moraWallpaperPopover").hidden=true;}
    if(event.altKey&&["1","2","3"].includes(event.key)){state.space=Number(event.key);saveState();renderSpaces();notify("Пространство "+state.space+" · preview");}
    if(event.altKey&&event.code==="Space"){event.preventDefault();toggleLauncher();}
  });
  renderLauncher();
})();