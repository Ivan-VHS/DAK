
(() => {
  "use strict";
  const DATA = {"apps":[{"id":"cockos","name":"Cockos","group":"Аудио","icon":"◒","description":"Аудиопроекты, треки, микшер, маршрутизация, эффекты и экспорт.","pages":["tracks","arrangement","mixer","routing","effects","samples","exports","settings"]},{"id":"kavun","name":"Kavun","group":"Медиа","icon":"▧","description":"Фотобиблиотека, альбомы, таймлайн, редактор и метаданные.","pages":["albums","timeline","editor","metadata","search","export","settings"]},{"id":"kabon","name":"Ka-bon","group":"Финансы","icon":"₴","description":"Счета, транзакции, бюджеты, категории и отчёты.","pages":["accounts","transactions","budgets","categories","reports","settings"]},{"id":"gloverty","name":"Gloverty","group":"Автоматизация","icon":"⌘","description":"Потоки, жесты, триггеры, разрешённые действия и история.","pages":["gestures","triggers","actions","history","permissions","settings"]},{"id":"po","name":"Po","group":"Навигация","icon":"⌖","description":"Места, маршруты, закладки, компас и поиск.","pages":["places","routes","bookmarks","compass","search","settings"]},{"id":"illidia","name":"Illidia","group":"Игры","icon":"▣","description":"Игровая библиотека, совместимость, контроллеры и профили запуска.","pages":["compatibility","launch-options","controllers","sessions","benchmarks","settings"]},{"id":"unify","name":"Unify","group":"Система","icon":"⛓","description":"Устройства, сопряжение, профили, соединения и диагностика.","pages":["pairing","profiles","connections","permissions","diagnostics","settings"]},{"id":"sestem","name":"Sestem","group":"Система","icon":"◈","description":"Процессы, службы, автозапуск, ресурсы и события.","pages":["processes","services","startup","resources","devices","events","settings"]},{"id":"setupup","name":"SetupUP","group":"Система","icon":"⚙","description":"Оформление, дисплей, аудио, сеть, ввод и доступность.","pages":["appearance","display","audio","network","input","accessibility","settings"]},{"id":"orriganize","name":"Orriganize","group":"Продуктивность","icon":"▦","description":"Проекты, задачи, календарь, коллекции и отчёты.","pages":["tasks","calendar","collections","reports","settings"]},{"id":"abriganza","name":"Abriganza","group":"Медиа","icon":"▤","description":"Библиотека ассетов, папки, теги, поиск и план переименования.","pages":["folders","tags","search","preview","rename-plan","settings"]},{"id":"olaab","name":"Olaab","group":"Медиа","icon":"♫","description":"Медиатека, аудио, видео, плейлисты и экспорт.","pages":["audio","video","playlists","metadata","export","settings"]},{"id":"concrete-thump","name":"Concrete Thump","group":"Аудио","icon":"▥","description":"Сэмпл-паки, чопы, паттерны, аранжировка и экспорт.","pages":["packs","samples","chops","patterns","arrangement","export","settings"]},{"id":"seu-beu","name":"Seu-Beu","group":"Безопасность","icon":"⬡","description":"Разрешения, privacy score, аудит и политики.","pages":["permissions","privacy-score","audit","policies","settings"]},{"id":"love-il","name":"Love-IL","group":"Заметки","icon":"♡","description":"Личная временная шкала, записи, вложения, поиск и экспорт.","pages":["entries","prompts","attachments","search","export","settings"]},{"id":"poi","name":"Poi","group":"Заметки","icon":"✎","description":"Входящие, заметки, коллекции, теги и поиск.","pages":["notes","search","collections","tags","settings"]},{"id":"poi-2","name":"Poi-2","group":"Знания","icon":"⌘","description":"Граф знаний, источники, коллекции и цитирования.","pages":["sources","collections","search","citations","settings"]},{"id":"po-2","name":"Po-2","group":"Навигация","icon":"➤","description":"Маршруты, места, закладки и навигационные настройки.","pages":["places","routes","bookmarks","compass","search","settings"]},{"id":"gamecharager","name":"GameCharager","group":"Игры","icon":"⚑","description":"Игровая библиотека, совместимость, профили и бенчмарки.","pages":["compatibility","launch-options","controllers","sessions","benchmarks","settings"]},{"id":"exedotexe","name":"EXEdotEXE","group":"Совместимость","icon":".EXE","description":"Инспекция Windows-приложений, runtime и планов запуска.","pages":["runtimes","prefixes","compatibility","logs","launch-plan","settings"]},{"id":"red-sparrow","name":"Red Sparrow","group":"Творчество","icon":"✳","description":"Проекты, canvas, ассеты, палитра, таймлайн и экспорт.","pages":["canvas","assets","palette","timeline","export","settings"]},{"id":"mora-ai","name":"Mora AI","group":"ИИ","icon":"✧","description":"Локальные модели, сессии, контекст, приватность и бюджеты.","pages":["sessions","context","privacy","capabilities","history","settings"]},{"id":"security","name":"Security","group":"Безопасность","icon":"⬢","description":"Защита, сканирования, события и карантинные сценарии.","pages":["scans","quarantine","allowlist","events","protection","settings"]},{"id":"updates","name":"Updates","group":"Система","icon":"↻","description":"Обновления, история, откат и восстановление.","pages":["available","history","rollback-plan","recovery","settings"]},{"id":"runtime","name":"Runtime","group":"Совместимость","icon":"⌁","description":"Runtime, префиксы, совместимость, логи и launch-plan.","pages":["runtimes","prefixes","compatibility","logs","launch-plan","settings"]},{"id":"workspace","name":"Workspace","group":"Рабочее место","icon":"▣","description":"Рабочие пространства, раскладки, сочетания и предпочтения.","pages":["layout","workspaces","shortcuts","preferences","settings"]},{"id":"provenance","name":"Provenance","group":"Доверие","icon":"⌑","description":"Источники, артефакты, хэши и проверка происхождения.","pages":["artifacts","hashes","sources","verification","reports","settings"]},{"id":"continuity","name":"Continuity","group":"Система","icon":"◷","description":"Службы, события, состояние и история непрерывности.","pages":["events","services","health","history","reports","settings"]},{"id":"mora-boost","name":"Mora Boost","group":"Игры","icon":"⚡","description":"Профили производительности и игровые бенчмарки.","pages":["compatibility","launch-options","controllers","sessions","benchmarks","settings"]},{"id":"desktop","name":"Desktop","group":"Рабочее место","icon":"▦","description":"Taskbar, dock, системный трей, snap, виджеты и виртуальные столы.","pages":["taskbar","dock","menu-bar","system-tray","quick-settings","notifications","virtual-desktops","window-management","widgets","search","accessibility","settings"]},{"id":"mora-commons","name":"Mora Commons","group":"Рабочее место","icon":"▤","description":"Каталог, категории, workbench-модули и зрелость интеграций.","pages":["categories","workbenches","maturity","search","settings"]},{"id":"jora","name":"Jora","group":"Автоматизация","icon":"⟲","description":"Проекты, workflow, шаблоны, runbooks и диагностика.","pages":["workflows","templates","runbooks","diagnostics","settings"]},{"id":"beelzebub-av","name":"Beelzebub AV","group":"Безопасность","icon":"◉","description":"Сканирование, карантин, allowlist, события и защита.","pages":["scans","quarantine","allowlist","events","protection","settings"]}],"services":[{"id":"hardware-monitor","name":"Монитор оборудования","group":"Нативные службы","icon":"◉","description":"CPU, память, температура, батарея, вентиляторы и история.","pages":["cpu","memory","thermal","battery","fans","history","settings"],"type":"service"},{"id":"driver-manager","name":"Инспектор драйверов","group":"Нативные службы","icon":"⌑","description":"Инвентаризация устройств, драйверы, подписи и диагностика. Только чтение.","pages":["devices","drivers","signatures","updates","diagnostics","settings"],"type":"service"},{"id":"gamepad-hardware","name":"Контроллеры","group":"Нативные службы","icon":"⌁","description":"Контроллеры, кнопки, оси, калибровочные профили. Изменения требуют хоста.","pages":["controllers","buttons","axes","calibration","profiles","settings"],"type":"service"},{"id":"audio-routing","name":"Маршрутизация аудио","group":"Нативные службы","icon":"♫","description":"Входы, выходы, маршруты, уровни, задержка и устройства.","pages":["inputs","outputs","routes","levels","latency","devices","settings"],"type":"service"},{"id":"ai-inference","name":"AI inference","group":"Нативные службы","icon":"✧","description":"Модели, провайдеры, сессии, память, приватность и бюджеты.","pages":["models","providers","sessions","memory","privacy","budgets","settings"],"type":"service"}],"workbenches":[{"id":"reaper-workbench","name":"Reaper Studio","group":"Экосистема","icon":"R","description":"Язык, компилятор, reference runtime, графический builder и инструменты разработки.","pages":["overview","open-confirmation"],"type":"workbench"},{"id":"pytyliki-workbench","name":"Pytyliki Workbench","group":"Экосистема","icon":"P","description":"Процессорная лаборатория: CPU, память, ISA, ABI, telemetry и диагностика.","pages":["overview","open-confirmation"],"type":"workbench"},{"id":"oplague-workbench","name":"OPlague Inspector","group":"Экосистема","icon":"O","description":"Read-only инспекция устройств, доказательства состояния и сведения о драйверах.","pages":["overview","open-confirmation"],"type":"workbench"},{"id":"ventusample-workbench","name":"VentuSample Studio","group":"Экосистема","icon":"V","description":"Аудиопроекты, сэмплы, паки, аранжировка и офлайн-рендер.","pages":["overview","open-confirmation"],"type":"workbench"},{"id":"kaskad-k3-workbench","name":"Kaskad K3","group":"Экосистема","icon":"K","description":"Общий workbench для гармонии, цветовых связей и интеграционных профилей.","pages":["overview","open-confirmation"],"type":"workbench"}],"counts":{"apps":33,"services":5,"workbenches":5}};
  const grid = document.getElementById("moraCatalogGrid");
  if (!grid) return;

  const entries = [
    ...DATA.apps.map(item => ({...item,type:"app"})),
    ...DATA.services,
    ...DATA.workbenches
  ];
  const search = document.getElementById("moraCatalogSearch");
  const count = document.getElementById("moraResultsCount");
  const detailDialog = document.getElementById("moraDetailDialog");
  const detailBody = document.getElementById("moraDetailBody");
  const windowsDialog = document.getElementById("moraWindowsDialog");
  const windowsList = document.getElementById("moraWindowsList");
  const windowCount = document.getElementById("moraWindowCount");
  let activeFilter = "all";
  let opened = [];
  let selectedRoute = "overview";
  let currentWorkspace = "01";

  const typeLabel = {app:"MORA PANEL",service:"NATIVE SERVICE",workbench:"ECOSYSTEM WORKBENCH"};
  const typeState = {app:"PANEL ONLY",service:"READ ONLY",workbench:"HOST HANDOFF"};
  const typeNotice = {
    app:"Маршрут открывается как внутренняя панель Mora. Этот HTML-preview не запускает нативный исполняемый файл.",
    service:"Предпросмотр службы ограничен интерфейсом. Доступ к устройствам, драйверам, аудиомаршрутам и системным данным требует DAK host adapter.",
    workbench:"Передача в рабочую среду требует allowlist и отдельного подтверждения нативного хоста. Здесь доступен только просмотр маршрута."
  };

  function make(tag, className, value) {
    const el = document.createElement(tag);
    if (className) el.className = className;
    if (value !== undefined) el.textContent = value;
    return el;
  }

  function render() {
    const query = (search?.value || "").trim().toLocaleLowerCase("ru");
    const visible = entries.filter(item => {
      const typeMatch = activeFilter === "all" || item.type === activeFilter;
      const haystack = [item.id,item.name,item.group,item.description,...(item.pages||[])].join(" ").toLocaleLowerCase("ru");
      return typeMatch && (!query || haystack.includes(query));
    });
    grid.replaceChildren();
    if (!visible.length) {
      const empty = make("div","mora-empty-state","Ничего не найдено. Попробуйте изменить поисковый запрос.");
      grid.append(empty);
    } else {
      for (const item of visible) grid.append(makeCard(item));
    }
    if (count) count.textContent = visible.length + " / " + entries.length + " маршрутов";
  }

  function makeCard(item) {
    const card = make("button","mora-app-card");
    card.type = "button";
    card.dataset.moraId = item.id;
    card.setAttribute("aria-label", item.name + ": открыть маршрут предпросмотра");
    const top = make("span","mora-app-card-top");
    top.append(make("span","mora-app-icon",item.icon),make("span","mora-app-type",typeState[item.type]));
    const title = make("h3","",item.name);
    const desc = make("p","",item.description);
    const foot = make("span","mora-app-card-foot");
    foot.append(make("b","",item.group),make("span","",item.id));
    card.append(top,title,desc,foot);
    card.addEventListener("click",()=>openEntry(item));
    return card;
  }

  function openEntry(item) {
    selectedRoute = (item.pages && item.pages[0]) || "overview";
    document.getElementById("moraDetailIcon").textContent = item.icon;
    document.getElementById("moraDetailType").textContent = typeLabel[item.type];
    document.getElementById("moraDetailTitle").textContent = item.name;
    detailBody.replaceChildren();

    const description = make("p","mora-detail-description",item.description);
    const meta = make("div","mora-detail-meta");
    meta.append(make("span","",item.id.toUpperCase()),make("span","",item.group.toUpperCase()),make("span","",typeState[item.type]));
    const routeLabel = make("div","mora-route-label","ДОСТУПНЫЕ РАЗДЕЛЫ");
    const routes = make("div","mora-route-list");
    const routePages = item.pages && item.pages.length ? item.pages : ["overview"];
    const routeStatus = make("p","mora-detail-status","Выбран маршрут: "+routePages[0]);
    routePages.forEach((page,index)=>{
      const button=make("button","",page.replace(/-/g," "));
      button.type="button";
      if(index===0) button.classList.add("is-active");
      button.addEventListener("click",()=>{
        routes.querySelectorAll("button").forEach(x=>x.classList.remove("is-active"));
        button.classList.add("is-active");
        selectedRoute=page;
        routeStatus.textContent="Выбран маршрут: "+page+" · открыт только локальный preview";
      });
      routes.append(button);
    });
    const notice = make("div","mora-detail-notice",typeNotice[item.type]);
    const actions = make("div","mora-detail-actions");
    const action = make("button","",item.type==="service"?"Обновить preview":item.type==="workbench"?"Предпросмотр передачи":"Открыть панель preview");
    action.type="button";
    action.addEventListener("click",()=>{
      const note = item.type==="service"
        ? "Локальная карточка обновлена. Системный снимок службы не запрашивался."
        : item.type==="workbench"
          ? "Маршрут "+item.name+" / "+selectedRoute+" подготовлен для просмотра. Нативный процесс не запускался."
          : "Панель "+item.name+" / "+selectedRoute+" показана в режиме preview. Нативный процесс не запускался.";
      routeStatus.textContent=note;
      trackWindow(item);
    });
    actions.append(action);
    detailBody.append(description,meta,routeLabel,routes,notice,routeStatus,actions);
    trackWindow(item);
    if (!detailDialog.open) detailDialog.showModal();
  }

  function trackWindow(item) {
    opened = [item,...opened.filter(x=>x.id!==item.id)].slice(0,12);
    if (windowCount) windowCount.textContent = String(opened.length);
  }

  function showWindows() {
    windowsList.replaceChildren();
    if (!opened.length) {
      windowsList.append(make("div","mora-empty-state","Окна предпросмотра ещё не открывались."));
    } else {
      opened.forEach(item=>{
        const button=make("button","mora-window-entry");
        button.type="button";
        const title=make("strong","",item.name);
        const meta=make("small","",typeState[item.type]+" · "+item.id);
        button.append(title,meta);
        button.addEventListener("click",()=>{
          if(windowsDialog.open) windowsDialog.close();
          openEntry(item);
        });
        windowsList.append(button);
      });
    }
    if(!windowsDialog.open) windowsDialog.showModal();
  }

  document.querySelectorAll("[data-mora-filter]").forEach(button=>{
    button.addEventListener("click",()=>{
      activeFilter=button.dataset.moraFilter;
      document.querySelectorAll("[data-mora-filter]").forEach(item=>{
        const active=item===button;
        item.classList.toggle("is-active",active);
        item.setAttribute("aria-pressed",String(active));
      });
      render();
    });
  });
  search?.addEventListener("input",render);
  document.getElementById("moraStartButton")?.addEventListener("click",()=>search?.focus());
  document.getElementById("moraWindowsButton")?.addEventListener("click",showWindows);
  document.getElementById("moraDetailClose")?.addEventListener("click",()=>detailDialog.close());
  document.getElementById("moraWindowsClose")?.addEventListener("click",()=>windowsDialog.close());

  const snapButton=document.getElementById("moraSnapButton");
  let snapMode=0;
  const snapModes=["wide","compact","two"];
  snapButton?.addEventListener("click",()=>{
    snapMode=(snapMode+1)%snapModes.length;
    const mode=snapModes[snapMode];
    grid.dataset.snapMode=mode;
    snapButton.setAttribute("aria-pressed",String(snapMode!==0));
    snapButton.innerHTML="<span>▦</span> Snap: "+({wide:"широкий",compact:"компактный",two:"2 колонки"}[mode]);
    if(mode==="wide") snapButton.innerHTML="<span>▦</span> Snap preview";
  });

  const accessibility=document.getElementById("moraAccessibilityButton");
  accessibility?.addEventListener("click",()=>{
    const active=document.documentElement.classList.toggle("mora-accessible");
    document.documentElement.classList.toggle("mora-reduced-motion",active);
    accessibility.setAttribute("aria-pressed",String(active));
    accessibility.textContent=active?"◉ Доступность: усилено":"◉ Доступность";
  });

  const trayButton=document.getElementById("moraTrayButton");
  const trayPanel=document.getElementById("moraTrayPanel");
  trayButton?.addEventListener("click",()=>{
    const open=trayPanel.hasAttribute("hidden");
    if(open) trayPanel.removeAttribute("hidden"); else trayPanel.setAttribute("hidden","");
    trayButton.setAttribute("aria-expanded",String(open));
  });
  document.querySelectorAll("[data-mora-quick]").forEach(button=>{
    button.addEventListener("click",()=>{
      const on=button.getAttribute("aria-pressed")!=="true";
      button.setAttribute("aria-pressed",String(on));
      const state=button.querySelector("b");
      if(state) state.textContent=on?"Вкл.":"Выкл.";
    });
  });

  document.querySelectorAll("[data-mora-workspace]").forEach(button=>{
    button.addEventListener("click",()=>{
      currentWorkspace=button.dataset.moraWorkspace;
      document.querySelectorAll("[data-mora-workspace]").forEach(item=>{
        const active=item===button;
        item.classList.toggle("is-active",active);
        item.setAttribute("aria-pressed",String(active));
      });
      const label=document.querySelector(".top-context strong");
      if(label) label.textContent="Рабочий стол "+currentWorkspace;
    });
  });

  render();
})();
