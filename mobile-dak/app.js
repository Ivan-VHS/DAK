(function () {
  "use strict";
  const Core = window.DAKAnthemCore;
  if (!Core) return;
  const $ = (selector, parent) => (parent || document).querySelector(selector);
  const $$ = (selector, parent) => Array.from((parent || document).querySelectorAll(selector));
  const apps = [
    {id:"files",name:"Файлы",glyph:"▤",category:"system",tag:"FILE MANAGER",route:"files",state:"LOCAL PICKER",description:"Выбор файлов пользователем и просмотр метаданных и небольших текстовых файлов."},
    {id:"terminal",name:"Терминал",glyph:">_",category:"system",tag:"DIAGNOSTICS",route:"terminal",state:"READ ONLY",description:"Разрешённые диагностические команды оболочки. Произвольный shell отключён."},
    {id:"system",name:"Система",glyph:"◫",category:"system",tag:"MONITOR",route:"system",state:"BROWSER API",description:"Сведения о сети, батарее, хранилище и дисплее из браузерных API."},
    {id:"settings",name:"Настройки",glyph:"⚙",category:"system",tag:"PREFERENCES",route:"settings",state:"LOCAL",description:"Локальные настройки вида, доступности и резервное копирование."},
    {id:"store",name:"Магазин",glyph:"▣",category:"system",tag:"CATALOG",route:"store",state:"CATALOG ONLY",description:"Каталог DAK и управление видимостью. Установка пакетов не подключена."},
    {id:"workspaces",name:"Рабочие столы",glyph:"▦",category:"system",tag:"SESSIONS",route:"workspaces",state:"LOCAL PROFILES",description:"Переключение локальных профилей и закреплённых приложений."},
    {id:"notifications",name:"Уведомления",glyph:"▤",category:"system",tag:"EVENT JOURNAL",route:"notifications",state:"LOCAL HISTORY",description:"История событий оболочки, без push-службы."},
    {id:"control",name:"Центр управления",glyph:"◈",category:"system",tag:"QUICK ACTIONS",route:"control",state:"SHELL ONLY",description:"Визуальные переключатели, не управляющие радиомодулями и устройством."},
    {id:"editor",name:"Заметки",glyph:"✎",category:"tools",tag:"FIELD NOTES",route:"editor",state:"LOCAL",description:"Локальные заметки в браузерном профиле."},
    {id:"reaper",name:"Reaper",glyph:"R",category:"ecosystem",tag:"LANGUAGE / IDE",state:"WORKBENCH NOT LINKED",description:"Язык и инструментарий Reaper. В PWA доступна карточка экосистемы."},
    {id:"ventusample",name:"VentuSample",glyph:"≋",category:"ecosystem",tag:"AUDIO WORKBENCH",state:"ANDROID PREVIEW",description:"Офлайн DSP-превью существует в Android companion; аудиоустройство PWA не подключено."},
    {id:"kavun",name:"Kavun",glyph:"▧",category:"ecosystem",tag:"PHOTO WORKBENCH",state:"CORE / PROVIDER PENDING",description:"Ядро поиска изображений присутствует в DAK; браузерный провайдер не подключён."},
    {id:"illidia",name:"Illidia",glyph:"◇",category:"ecosystem",tag:"GAME LAUNCHER",state:"CATALOG ONLY",description:"Игровой запуск требует доверенного native launcher. PWA не запускает игры."},
    {id:"kabon",name:"Ka-bon",glyph:"₴",category:"ecosystem",tag:"FINANCE",state:"NOT LINKED",description:"Финансовый проект; банковские и платёжные данные не запрашиваются."},
    {id:"gloverty",name:"Gloverty",glyph:"↝",category:"ecosystem",tag:"AUTOMATION",state:"NOT LINKED",description:"Автоматизация и жесты ждут native host."},
    {id:"unify",name:"Unify",glyph:"⇄",category:"ecosystem",tag:"DEVICES",state:"NOT LINKED",description:"Интеграция устройств; драйверы и системные параметры не меняются."}
  ];
  const routeNames = {home:"Рабочий стол",apps:"Приложения",files:"Файлы",terminal:"Терминал",system:"Система",settings:"Настройки",store:"Магазин",workspaces:"Рабочие столы",notifications:"Уведомления",control:"Центр управления",editor:"Заметки"};
  const state = Core.loadState();
  let activeFilter = "all";
  let selectedFiles = [];
  let toastTimer = 0;

  function save() {
    const ok = Core.saveState(null, state);
    const label = $("#notes-save-state");
    if (label) label.textContent = ok ? "Сохранено локально" : "Хранилище недоступно — сессия временная";
    return ok;
  }
  function toast(message) {
    const target = $("#toast");
    if (!target) return;
    target.textContent = message;
    target.classList.add("show");
    clearTimeout(toastTimer);
    toastTimer = setTimeout(() => target.classList.remove("show"), 2300);
  }
  function notify(title, detail, group) {
    state.notifications.push({
      id:"evt-" + Date.now().toString(36) + "-" + Math.random().toString(36).slice(2,6),
      title:String(title).slice(0,100), detail:String(detail || "").slice(0,240),
      group:String(group || "DAK").slice(0,32), at:new Date().toISOString()
    });
    state.notifications = state.notifications.slice(-Core.MAX_NOTIFICATIONS);
    save();
    window.DAKAnthemUX?.publishNotification?.(title, detail, group);
    renderEvents();
  }
  function currentWorkspace() {
    return state.workspaces.find((item) => item.id === state.currentWorkspace) || state.workspaces[0];
  }
  function go(id) {
    id = id === "desktop" ? "home" : id;
    if (!Core.SCREEN_IDS.includes(id) || !$("#" + id)) return false;
    $$(".screen").forEach((screen) => screen.classList.toggle("hidden", screen.id !== id));
    $$(".nav-item[data-screen]").forEach((button) => button.classList.toggle("active", button.dataset.screen === id));
    if (id === "system") refreshSystem();
    if (id === "workspaces") renderWorkspaces();
    if (id === "notifications") renderNotifications();
    window.scrollTo({top:0,behavior:state.settings.reduceMotion ? "auto" : "smooth"});
    return true;
  }
  function addEvent(parent, tag, className, value) {
    const node = document.createElement(tag);
    if (className) node.className = className;
    if (value !== undefined) node.textContent = value;
    parent.append(node);
    return node;
  }
  function appTile(app, compact) {
    const button = document.createElement("button");
    button.type = "button"; button.className = "app-tile"; button.dataset.app = app.id;
    const pinned = currentWorkspace().pinned.includes(app.id);
    button.setAttribute("aria-label", app.name + (pinned ? ", закреплено" : ""));
    addEvent(button,"span","app-icon " + (app.category === "system" ? "red" : app.category === "tools" ? "yellow" : "muted"),app.glyph);
    addEvent(button,"span","",app.name);
    addEvent(button,"small","",(pinned ? "★ " : "") + (compact ? app.tag : app.state));
    let longPressed = false;
    button.addEventListener("click",() => { if (longPressed) { longPressed=false; return; } openApp(app.id); });
    button.addEventListener("contextmenu",(event) => { event.preventDefault(); togglePin(app.id); });
    let timer = 0;
    button.addEventListener("touchstart",() => { timer=setTimeout(() => { timer=0; longPressed=true; togglePin(app.id); },620); },{passive:true});
    ["touchend","touchmove","touchcancel"].forEach((eventName) => button.addEventListener(eventName,() => { if(timer)clearTimeout(timer); timer=0; },{passive:true}));
    button.addEventListener("keydown",(event) => { if(event.shiftKey && event.key==="F10"){event.preventDefault();togglePin(app.id);} });
    return button;
  }
  function openApp(id) {
    const app = apps.find((item) => item.id === id);
    if (!app || state.appEnabled[id] === false) return toast("Приложение скрыто в лаунчере");
    if (app.route) go(app.route);
    else {
      const target = $("#app-detail-content");
      target.replaceChildren();
      const card = addEvent(target,"section","app-detail-card");
      addEvent(card,"p","eyebrow",app.tag + " / DAK ECOSYSTEM");
      addEvent(card,"h2","",app.name);
      addEvent(card,"p","",app.description);
      addEvent(card,"span","state-pill",app.state);
      addEvent(card,"p","", "Запуск внешних программ в PWA выключен. Для интеграции нужны подтверждённый компонент, API, разрешения и отдельный доверенный native host.");
      go("app-detail");
    }
    notify("Открыто приложение",app.name + " · " + app.state,"APPLICATION");
  }
  function togglePin(id) {
    const workspace = currentWorkspace();
    const present = workspace.pinned.includes(id);
    if (!present && workspace.pinned.length >= 12) return toast("Лимит — 12 закреплённых приложений");
    workspace.pinned = present ? workspace.pinned.filter((x) => x !== id) : workspace.pinned.concat(id);
    save(); renderApps(); renderWorkspaces(); renderHomeWorkspace();
    notify(present ? "Откреплено" : "Закреплено",apps.find((x)=>x.id===id)?.name || id,"WORKSPACE");
  }
  function renderApps() {
    const query = ($("#app-search")?.value || "").trim().toLocaleLowerCase("ru");
    const target = $("#app-catalog");
    target.replaceChildren();
    const results = apps.filter((app) => state.appEnabled[app.id] !== false &&
      (activeFilter === "all" || app.category === activeFilter) &&
      (app.name + " " + app.tag + " " + app.description).toLocaleLowerCase("ru").includes(query));
    results.forEach((app) => target.append(appTile(app,false)));
    if (!results.length) addEvent(target,"p","footnote","Совпадений нет. Измените запрос или категорию.");
    const home = $("#home-apps");
    home.replaceChildren();
    const pinned = currentWorkspace().pinned.map((id)=>apps.find((app)=>app.id===id)).filter((app)=>app && state.appEnabled[app.id]!==false);
    const rest = apps.filter((app)=>app.route && state.appEnabled[app.id]!==false && !pinned.some((p)=>p.id===app.id));
    pinned.concat(rest).slice(0,8).forEach((app)=>home.append(appTile(app,true)));
    renderStore();
  }
  function renderStore() {
    const target=$("#store-list"); target.replaceChildren();
    apps.forEach((app) => {
      const row=addEvent(target,"div","store-row");
      addEvent(row,"span","store-icon",app.glyph);
      const info=addEvent(row,"div","store-info");
      addEvent(info,"b","",app.name);
      addEvent(info,"small","",app.tag + " · " + app.state);
      const action=addEvent(row,"button","store-action",state.appEnabled[app.id]===false?"СКРЫТО":"В ЛАУНЧЕРЕ");
      action.type="button"; action.classList.toggle("enabled",state.appEnabled[app.id]!==false);
      action.addEventListener("click",()=>{const visible=state.appEnabled[app.id]!==false;state.appEnabled[app.id]=!visible;save();renderApps();notify("Каталог обновлён",app.name+(visible?" скрыто из лаунчера":" добавлено в лаунчер"),"STORE");});
    });
  }
  function renderWorkspaces() {
    const target=$("#workspace-list"); target.replaceChildren();
    state.workspaces.forEach((workspace,index)=>{
      const card=addEvent(target,"article","workspace-card"+(workspace.id===state.currentWorkspace?" active":""));
      addEvent(card,"small","",""+String(index+1).padStart(2,"0")+" / PROFILE");
      addEvent(card,"h3","",workspace.name);
      addEvent(card,"p","",workspace.pinned.map((id)=>apps.find((app)=>app.id===id)?.name||id).join(" · ")||"Нет закреплённых приложений");
      addEvent(card,"small","",workspace.id===state.currentWorkspace?"ACTIVE WORKSPACE":"LOCAL PROFILE");
      const use=addEvent(card,"button","",workspace.id===state.currentWorkspace?"АКТИВЕН":"ОТКРЫТЬ");
      use.type="button"; use.disabled=workspace.id===state.currentWorkspace;
      use.addEventListener("click",()=>{state.currentWorkspace=workspace.id;save();renderWorkspaces();renderApps();renderHomeWorkspace();notify("Рабочий стол изменён",workspace.name,"WORKSPACE");});
    });
  }
  function addWorkspace() {
    if(state.workspaces.length>=Core.MAX_WORKSPACES)return toast("Достигнут лимит из 8 рабочих столов");
    const name=window.prompt("Название рабочего стола");
    if(!name)return;
    const clean=name.trim().slice(0,32);
    if(!clean)return;
    const id="ws-"+Date.now().toString(36);
    state.workspaces.push({id,name:clean,pinned:[]});state.currentWorkspace=id;save();renderWorkspaces();renderApps();renderHomeWorkspace();notify("Рабочий стол создан",clean,"WORKSPACE");
  }
  function renderHomeWorkspace() {
    const target=$("#home-workspace"), workspace=currentWorkspace();
    target.replaceChildren();
    const copy=addEvent(target,"div","");
    addEvent(copy,"b","",workspace.name);
    addEvent(copy,"small","",workspace.pinned.length+" закреплённых инструментов · локальный профиль");
    const button=addEvent(target,"button","secondary-button","УПРАВЛЕНИЕ");
    button.type="button";button.addEventListener("click",()=>go("workspaces"));
  }
  function eventCard(item) {
    const row=addEvent(document.createDocumentFragment(),"article","event-row");
    addEvent(row,"span","event-mark","•");
    const body=addEvent(row,"div","event-copy");
    addEvent(body,"b","",item.title);
    addEvent(body,"small","",item.detail+" · "+new Date(item.at).toLocaleString());
    addEvent(row,"span","event-group",item.group);
    return row;
  }
  function renderEvents() {
    const target=$("#home-events"); target.replaceChildren();
    state.notifications.slice(-4).reverse().forEach((item)=>target.append(eventCard(item)));
    if(!target.children.length)addEvent(target,"p","empty-cell","Пока нет новых событий.");
  }
  function renderNotifications() {
    const target=$("#notification-list"); target.replaceChildren();
    state.notifications.slice().reverse().forEach((item)=>target.append(eventCard(item)));
    if(!target.children.length)addEvent(target,"p","empty-cell","Локальных событий пока нет.");
  }
  function renderFiles() {
    const target=$("#file-list");target.replaceChildren();
    if(!selectedFiles.length){const row=addEvent(target,"tr","");const cell=addEvent(row,"td","empty-cell","Нет выбранных файлов.");cell.colSpan=5;return;}
    selectedFiles.forEach((file,index)=>{
      const row=addEvent(target,"tr","");
      addEvent(row,"td","",file.webkitRelativePath||file.name);
      addEvent(row,"td","",file.type||"неизвестно");
      addEvent(row,"td","",Core.formatBytes(file.size));
      addEvent(row,"td","",file.lastModified?new Date(file.lastModified).toLocaleDateString():"—");
      const cell=addEvent(row,"td","");
      const button=addEvent(cell,"button","text-link","ПРОСМОТР");
      button.type="button";button.disabled=file.size>1024*1024 || !isTextFile(file);
      button.title=button.disabled?"Текст до 1 МиБ":"Предпросмотр";
      button.addEventListener("click",()=>previewFile(index));
    });
  }
  function isTextFile(file) {
    const ext=(file.name.split(".").pop()||"").toLowerCase();
    return file.type.startsWith("text/") || ["txt","md","json","csv","log","xml","yaml","yml","ini","rpr","c","h","cpp","js","css","html"].includes(ext);
  }
  async function previewFile(index) {
    const file=selectedFiles[index]; if(!file || file.size>1024*1024 || !isTextFile(file))return;
    const panel=$("#file-preview"),out=$("#file-preview-content");
    try { const text=await file.slice(0,256*1024).text();out.textContent=text;panel.classList.remove("hidden"); }
    catch(_) { toast("Не удалось прочитать выбранный файл"); }
  }
  function terminalWrite(text,kind) {
    const output=$("#terminal-output");const line=addEvent(output,"div","terminal-line"+(kind?" "+kind:""),text);output.scrollTop=output.scrollHeight;return line;
  }
  async function terminalCommand(line) {
    if(!line.trim())return;
    terminalWrite("ivan@dak:~$ "+line,"terminal-prompt");
    let parsed;
    try{parsed=Core.parseTerminalCommand(line);}catch(error){terminalWrite("ОТКЛОНЕНО · "+error.message,"terminal-error");return;}
    const storage=async()=>{try{const data=await navigator.storage?.estimate?.();return data?Core.formatBytes(data.usage)+" / "+Core.formatBytes(data.quota):"API НЕ ДОСТУПЕН";}catch(_){return "API НЕ ДОСТУПЕН";}};
    const battery=async()=>{try{const b=await navigator.getBattery?.();return b?Math.round(b.level*100)+"%"+(b.charging?" · зарядка":""):"API НЕ ДОСТУПЕН";}catch(_){return "API НЕ ДОСТУПЕН";}};
    const messages={
      help:"help · status · apps · time · storage · battery · network · workspace · notifications · open <known-target> · clear",
      status:"DAK ANTHEM / BLACKLINE · LOCAL PWA · KERNEL SESSION NOT CONNECTED",
      apps:apps.map((app)=>app.id+" — "+app.name+" ["+app.state+"]").join("\n"),
      time:new Date().toLocaleString(),
      network:navigator.onLine?"ONLINE · браузер сообщил о доступе к сети":"OFFLINE · локальные данные доступны",
      workspace:currentWorkspace().name+" · "+currentWorkspace().pinned.length+" закреплённых приложений",
      notifications:state.notifications.length+" локальных событий"
    };
    if(parsed.command==="clear"){$("#terminal-output").replaceChildren();return;}
    if(parsed.command==="storage"){terminalWrite("Storage: "+await storage());return;}
    if(parsed.command==="battery"){terminalWrite("Battery: "+await battery());return;}
    if(parsed.command==="open"){
      if(routeNames[parsed.target]){go(parsed.target);terminalWrite("Открыт экран: "+routeNames[parsed.target]);return;}
      const app=apps.find((item)=>item.id===parsed.target);if(app){openApp(app.id);terminalWrite("Открыта карточка: "+app.name);return;}
    }
    terminalWrite(messages[parsed.command]||"UNKNOWN COMMAND","terminal-result");
  }
  function capabilityRow(title,status,detail) {
    const row=addEvent(document.createDocumentFragment(),"div","capability-row");
    const info=addEvent(row,"div","");
    addEvent(info,"b","",title);addEvent(info,"small","",detail);
    addEvent(row,"span","state-pill",status);
    return row;
  }
  async function refreshSystem() {
    const metrics=$("#system-metrics"),list=$("#capability-list");
    metrics.replaceChildren();list.replaceChildren();
    let batteryText="Недоступно",storageText="Недоступно",storageInfo=null;
    try{const b=await navigator.getBattery?.();if(b)batteryText=Math.round(b.level*100)+"%"+(b.charging?" · зарядка":"");}catch(_){}
    try{storageInfo=await navigator.storage?.estimate?.();if(storageInfo)storageText=Core.formatBytes(storageInfo.usage)+" / "+Core.formatBytes(storageInfo.quota);}catch(_){}
    const network=navigator.onLine?"ONLINE":"OFFLINE";
    const conn=navigator.connection;
    const values=[
      ["СЕТЬ",network,conn&&conn.effectiveType?conn.effectiveType:"Browser online status"],
      ["АККУМУЛЯТОР",batteryText,"Battery Status API"],
      ["ХРАНИЛИЩЕ",storageText,"Storage Estimate API"],
      ["CPU",navigator.hardwareConcurrency?String(navigator.hardwareConcurrency)+" логических потоков":"Недоступно","Browser hint · не загрузка CPU"],
      ["ПАМЯТЬ",navigator.deviceMemory?String(navigator.deviceMemory)+" GiB · approx.":"Недоступно","Browser hint · не полная RAM"],
      ["ДИСПЛЕЙ",screen.width+" × "+screen.height,"DPR "+(window.devicePixelRatio||1)]
    ];
    values.forEach((item)=>{const card=addEvent(metrics,"article","system-card");addEvent(card,"span","",""+item[0]);addEvent(card,"strong","",item[1]);addEvent(card,"small","",item[2]);});
    const checks=[
      ["Kernel session","NOT CONNECTED","Native DAK session transport is absent"],
      ["CPU / GPU utilisation","NOT EXPOSED","Browser APIs do not provide process telemetry"],
      ["Process list / services","NOT EXPOSED","No host inventory capability"],
      ["Radio control","NOT CONNECTED","No Android / device-control broker"],
      ["Storage usage estimate",storageInfo?"AVAILABLE":"UNAVAILABLE","Browser Storage API, origin-scoped"],
      ["Battery status",batteryText!=="Недоступно"?"AVAILABLE":"UNAVAILABLE","Browser Battery API, device support varies"],
      ["Service worker",("serviceWorker" in navigator)?"SUPPORTED":"UNAVAILABLE","PWA offline shell only"]
    ];
    checks.forEach((item)=>list.append(capabilityRow(item[0],item[1],item[2])));
    $("#home-network").textContent=network;
    $("#home-network-detail").textContent=conn&&conn.effectiveType?conn.effectiveType:"Браузерный статус";
    $("#home-storage").textContent=storageText;
    $("#network-status").textContent=network;
    $("#battery-status").textContent=batteryText==="Недоступно"?"АККУМУЛЯТОР —":"АКБ "+batteryText;
  }
  function renderControl() {
    const target=$("#quick-toggle-grid");target.replaceChildren();
    const toggles=[
      ["wifiUi","Wi-Fi","Визуальный статус","◉"],["bluetoothUi","Bluetooth","Визуальный статус","ᛒ"],
      ["airplaneUi","Режим полёта","Визуальный статус","✈"],["quietUi","Не беспокоить","Локальный фокус","☾"]
    ];
    toggles.forEach(([key,title,detail,glyph])=>{
      const button=addEvent(target,"button","quick-toggle"+(state.control[key]?" on":""));
      button.type="button";addEvent(button,"span","quick-glyph",glyph);addEvent(button,"b","",title);addEvent(button,"small","",detail);
      button.setAttribute("aria-pressed",String(state.control[key]));
      button.addEventListener("click",()=>{state.control[key]=!state.control[key];save();renderControl();if(key==="quietUi"&&state.control.quietUi)notify("Фокус включён","Скрытие локальных событий не блокируется","CONTROL");});
    });
    $("#brightness").value=state.control.brightness;$("#brightness-value").textContent=state.control.brightness+"%";
    $("#volume").value=state.control.volume;$("#volume-value").textContent=state.control.volume+"%";
  }
  function applySettings() {
    const s=state.settings,root=document.documentElement;
    root.dataset.theme=s.theme;root.dataset.reduceMotion=String(s.reduceMotion);root.dataset.highContrast=String(s.highContrast);root.dataset.powerSaver=String(s.powerSaver);
    document.body.classList.toggle("light",s.theme==="light");
    root.style.setProperty("--ux-font-scale",String(s.fontScale));
    $("#theme-toggle").setAttribute("aria-pressed",String(s.theme==="light"));
    $("#font-scale").value=String(Math.round(s.fontScale*100));
    $("#reduce-motion").checked=s.reduceMotion;$("#high-contrast").checked=s.highContrast;$("#power-saver").checked=s.powerSaver;
    window.DAKAnthemUX?.syncPreferences?.(s);
  }
  function setPreference(key,value) {
    if(key==="theme"&&["dark","light"].includes(value))state.settings.theme=value;
    else if(["reduceMotion","highContrast","powerSaver"].includes(key)&&typeof value==="boolean")state.settings[key]=value;
    else if(key==="fontScale"&&Number.isFinite(value))state.settings.fontScale=Math.max(.8,Math.min(1.4,value));
    else return false;
    applySettings();save();return true;
  }
  function exportSettings() {
    const blob={contract:Core.SETTINGS_CONTRACT,exportedAt:new Date().toISOString(),preferences:state.settings};
    const url=URL.createObjectURL(new Blob([JSON.stringify(blob,null,2)],{type:"application/json"}));
    const anchor=document.createElement("a");anchor.href=url;anchor.download="dak-anthem-blackline-settings.json";anchor.click();URL.revokeObjectURL(url);toast("Резервная копия настроек создана");
  }
  async function importSettings(file) {
    if(!file)return;
    try{
      if(file.size>65536)throw new Error("Файл больше 64 КиБ");
      const imported=Core.validateSettingsImport(await file.text());
      state.settings=Object.assign({},state.settings,imported);applySettings();save();notify("Настройки импортированы","Параметры BLACKLINE обновлены","SETTINGS");
    }catch(error){toast("Импорт отклонён: "+error.message);}
  }
  function settingsTab(name) {
    $$("[data-settings-tab]").forEach((button)=>button.classList.toggle("selected",button.dataset.settingsTab===name));
    const heading=$(".panel-heading h2",$("#settings-panel"));
    if(heading)heading.textContent=({appearance:"Внешний вид",accessibility:"Доступность",storage:"Локальные данные",about:"О DAK ANTHEM"})[name]||"Настройки";
    $$(".setting-row").forEach((row)=>{row.hidden=name==="storage"||name==="about"||(name==="accessibility"&&!/масштаб|анимац|контраст/i.test(row.textContent))||(name==="appearance"&&/уменьшить|контраст|энергосберегающий/i.test(row.textContent));});
    $(".settings-actions").hidden=name!=="appearance";
    let reset=$("#reset-local-state");
    if(name==="storage"){
      $("#settings-helper").textContent="Заметки, настройки, рабочие столы и журнал хранятся локально в браузере. Выбранные файлы не сохраняются после закрытия вкладки.";
      if(!reset){reset=addEvent($("#settings-panel"),"button","secondary-button","СБРОСИТЬ ЛОКАЛЬНОЕ СОСТОЯНИЕ");reset.id="reset-local-state";reset.type="button";reset.addEventListener("click",()=>{if(!confirm("Удалить настройки, заметки, рабочие столы и историю ANTHEM?"))return;localStorage.removeItem(Core.STORAGE_KEY);localStorage.removeItem("dak.anthem.shell-ux.v1");location.reload();});}
      reset.hidden=false;
    }else{
      if(reset)reset.hidden=true;
      $("#settings-helper").textContent=name==="about"?"DAK ANTHEM — мобильная PWA-оболочка. BLACKLINE — визуальная система. PWA не является ROM, прошивкой или kernel session.":"Эти параметры меняют только интерфейс и локальные данные оболочки.";
    }
  }
  function renderPalette(query) {
    const target=$("#palette-results");target.replaceChildren();
    const q=(query||"").toLocaleLowerCase("ru");
    const matches=Object.entries(routeNames).filter(([id,name])=>(id+" "+name).toLocaleLowerCase("ru").includes(q));
    apps.filter((app)=>app.name.toLocaleLowerCase("ru").includes(q)||app.id.includes(q)).forEach((app)=>matches.push([app.id,app.name]));
    matches.slice(0,24).forEach(([id,name])=>{const button=addEvent(target,"button","palette-item",name+" / "+id);button.type="button";button.addEventListener("click",()=>{go(routeNames[id]?id:"app-detail");if(!routeNames[id])openApp(id);$("#command-palette").classList.add("hidden");});});
    if(!target.children.length)addEvent(target,"p","empty-cell","Ничего не найдено.");
  }
  function updateClock() {
    const now=new Date();
    const time=now.toLocaleTimeString([],{hour:"2-digit",minute:"2-digit"});
    $("#clock").textContent=time;$("#hero-clock").innerHTML=time.replace(":","<span>:</span>");
    $("#date").textContent=now.toLocaleDateString("ru-RU",{weekday:"long",day:"2-digit",month:"long",year:"numeric"}).toUpperCase();
  }
  function bind() {
    $$(".nav-item[data-screen]").forEach((button)=>button.addEventListener("click",()=>go(button.dataset.screen)));
    $$("[data-go]").forEach((button)=>button.addEventListener("click",()=>go(button.dataset.go)));
    $("#app-search").addEventListener("input",renderApps);
    $$("#app-filters button").forEach((button)=>button.addEventListener("click",()=>{activeFilter=button.dataset.filter;$$("#app-filters button").forEach((item)=>item.classList.toggle("selected",item===button));renderApps();}));
    $("#pick-files").addEventListener("click",()=>$("#file-input").click());
    $("#pick-folder").addEventListener("click",()=>$("#folder-input").click());
    const picked=(event)=>{selectedFiles=Array.from(event.target.files||[]).slice(0,100);renderFiles();notify("Файлы выбраны",selectedFiles.length+" элементов · без загрузки в сеть","FILES");};
    $("#file-input").addEventListener("change",picked);$("#folder-input").addEventListener("change",picked);
    $("#close-file-preview").addEventListener("click",()=>$("#file-preview").classList.add("hidden"));
    $("#terminal-form").addEventListener("submit",async(event)=>{event.preventDefault();const input=$("#terminal-input");const command=input.value;input.value="";await terminalCommand(command);});
    $$("[data-command]").forEach((button)=>button.addEventListener("click",()=>terminalCommand(button.dataset.command)));
    $("#refresh-system").addEventListener("click",refreshSystem);
    $("#clear-notifications").addEventListener("click",()=>{state.notifications=[];save();renderNotifications();renderEvents();toast("Локальная история очищена");});
    $("#add-workspace").addEventListener("click",addWorkspace);
    $("#brightness").addEventListener("input",(event)=>{state.control.brightness=Number(event.target.value);$("#brightness-value").textContent=state.control.brightness+"%";save();});
    $("#volume").addEventListener("input",(event)=>{state.control.volume=Number(event.target.value);$("#volume-value").textContent=state.control.volume+"%";save();});
    $("#theme-toggle").addEventListener("click",()=>{setPreference("theme",state.settings.theme==="dark"?"light":"dark");notify("Тема изменена",state.settings.theme,"SETTINGS");});
    $("#font-scale").addEventListener("input",(event)=>setPreference("fontScale",Number(event.target.value)/100));
    [["#reduce-motion","reduceMotion"],["#high-contrast","highContrast"],["#power-saver","powerSaver"]].forEach(([selector,key])=>$(selector).addEventListener("change",(event)=>{setPreference(key,event.target.checked);notify("Настройка изменена",key,"SETTINGS");}));
    $("#export-settings").addEventListener("click",exportSettings);
    $("#import-settings").addEventListener("click",()=>$("#settings-import-file").click());
    $("#settings-import-file").addEventListener("change",async(event)=>{await importSettings(event.target.files&&event.target.files[0]);event.target.value="";});
    $("#notes").value=state.notes;$("#notes-count").textContent=state.notes.length+" / "+Core.MAX_NOTES_CHARS;
    $("#notes").addEventListener("input",(event)=>{state.notes=event.target.value.slice(0,Core.MAX_NOTES_CHARS);$("#notes-count").textContent=state.notes.length+" / "+Core.MAX_NOTES_CHARS;save();});
    $$("[data-settings-tab]").forEach((button)=>button.addEventListener("click",()=>settingsTab(button.dataset.settingsTab)));
    $("#palette-open").addEventListener("click",openPalette);$("#profile").addEventListener("click",openPalette);
    $("#palette-close").addEventListener("click",()=>$("#command-palette").classList.add("hidden"));
    $("#command-palette").addEventListener("click",(event)=>{if(event.target.id==="command-palette")event.currentTarget.classList.add("hidden");});
    $("#palette-search").addEventListener("input",(event)=>renderPalette(event.target.value));
    document.addEventListener("keydown",(event)=>{if(!window.DAKAnthemUX&&(event.ctrlKey||event.metaKey)&&event.key.toLowerCase()==="k"){event.preventDefault();openPalette();}if(event.key==="Escape")$("#command-palette").classList.add("hidden");});
    window.addEventListener("online",()=>{refreshSystem();notify("Сеть восстановлена","Данные остались локальными; синхронизация не выполняется","SYSTEM");});
    window.addEventListener("offline",()=>{refreshSystem();notify("Нет сетевого подключения","Локальный режим продолжает работать","SYSTEM");});
  }
  function openPalette(){const modal=$("#command-palette");modal.classList.remove("hidden");$("#palette-search").value="";renderPalette("");$("#palette-search").focus();}
  function boot() {
    window.DAKAnthemApp=Object.freeze({setPreference});
    bind();applySettings();settingsTab("appearance");
    renderApps();renderStore();renderFiles();renderControl();renderWorkspaces();renderHomeWorkspace();renderEvents();renderNotifications();
    updateClock();refreshSystem();terminalWrite("DAK ANTHEM / BLACKLINE · LOCAL DIAGNOSTICS");
    terminalWrite("Kernel session: NOT CONNECTED · Native bridge: "+(window.DAKAnthemBridge?window.DAKAnthemBridge.state().mode:"UNAVAILABLE"));
    terminalWrite("Введите help для списка разрешённых команд.","terminal-dim");
    setInterval(updateClock,30000);
    if("serviceWorker" in navigator && location.protocol!=="file:")navigator.serviceWorker.register("./sw.js").then(()=>{$("#home-session").textContent="PWA / OFFLINE READY";}).catch(()=>{$("#home-session").textContent="LOCAL PWA";});
  }
  if(document.readyState==="loading")document.addEventListener("DOMContentLoaded",boot,{once:true});else boot();
})();