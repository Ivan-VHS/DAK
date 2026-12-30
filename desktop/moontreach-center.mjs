import { loadSystemFabric, renderSystemFabric } from "./system-fabric.mjs";
const COMPONENTS = [
  {id:"boot",name:"Boot",layer:"Загрузка",depends:[]},
  {id:"abi",name:"ABI",layer:"Контракты",depends:[]},
  {id:"memory",name:"Memory",layer:"Память",depends:["boot","abi"]},
  {id:"kernel",name:"Kernel",layer:"Ядро",depends:["boot","abi","memory"]},
  {id:"security",name:"Security",layer:"Безопасность",depends:["abi","runtime"]},
  {id:"drivers",name:"Drivers",layer:"Устройства",depends:["kernel","abi","memory"]},
  {id:"storage",name:"Storage",layer:"Хранилище",depends:["kernel","drivers"]},
  {id:"network",name:"Network",layer:"Сеть",depends:["kernel","drivers","abi"]},
  {id:"runtime",name:"Runtime",layer:"Исполнение",depends:["abi"]},
  {id:"desktop",name:"Mora Desktop",layer:"Рабочий стол",depends:["runtime","drivers"]},
  {id:"toolchain",name:"Toolchain",layer:"Инструменты",depends:["abi","runtime"]},
  {id:"delivery",name:"Delivery",layer:"Обновления",depends:["security","runtime","storage"]},
  {id:"ci",name:"CI / Evidence",layer:"Доказательства",depends:[]}
];
const POSITIONS = {
  boot:[54,40],abi:[304,40],memory:[554,40],kernel:[554,230],security:[54,230],
  drivers:[804,230],storage:[804,420],network:[554,420],runtime:[304,230],
  desktop:[54,420],toolchain:[304,420],delivery:[804,40],ci:[404,580]
};
const STATUS = {healthy:"В норме",degraded:"Нужна проверка",critical:"Критично",offline:"Недоступен",planned:"Запланирован",unknown:"Нет телеметрии"};
const SEVERITY = {critical:"Критический",high:"Высокий",medium:"Средний",low:"Низкий",unknown:"Не оценён"};
const STATES = new Set(Object.keys(STATUS));
const LEVELS = new Set(Object.keys(SEVERITY));
const CAPABILITIES = new Set([
  "components.read","risks.read","improvements.read","updates.read",
  "updates.select_channel","updates.stage","updates.activate","updates.rollback"
]);
const ACTIVE = new WeakMap();
const PULSE_ACTIVE = new WeakMap();
const POLL_MS = 30000;
const OVERVIEW_FEED = { listeners: new Set(), snapshot: null, error: "", pending: null, timer: null };
const $ = (s,r) => r.querySelector(s);
const esc = (v) => String(v ?? "").replace(/[&<>"']/g,(c)=>({"&":"&amp;","<":"&lt;",">":"&gt;",'"':"&quot;","'":"&#39;"}[c]));
const sha = (v) => typeof v==="string" && /^(?:[0-9a-f]{40}|[0-9a-f]{64})$/i.test(v);
const dateOK = (v) => typeof v==="string" && Number.isFinite(Date.parse(v));

export function validateOverview(value) {
  if(!value || typeof value!=="object" || Array.isArray(value) || value.schema!=="dak.moontreach.control-center.v1" || value.version!==1) throw new TypeError("Неподдерживаемая схема снимка MoonTreach.");
  if(!dateOK(value.observed_at)) throw new TypeError("Отсутствует достоверное время наблюдения.");
  if(value.source?.connected!==true || value.source?.runtime!=="native-host") throw new TypeError("Источник не подтверждён как нативный DAK Host.");
  if(!Array.isArray(value.source.capabilities) || value.source.capabilities.length>32
      || value.source.capabilities.some((item)=>typeof item!=="string" || !CAPABILITIES.has(item))
      || new Set(value.source.capabilities).size!==value.source.capabilities.length) {
    throw new TypeError("Список Host capabilities некорректен.");
  }
  if(typeof value.updates?.staged!=="boolean" || typeof value.updates?.rollback_ready!=="boolean") {
    throw new TypeError("Состояние staging и rollback должно быть подтверждено Host.");
  }
  if(!Array.isArray(value.components) || value.components.length>128 || !Array.isArray(value.risks) || value.risks.length>100 || !Array.isArray(value.improvements) || value.improvements.length>100 || !value.updates) throw new TypeError("Снимок содержит неполные или превышающие лимит данные.");
  const ids=new Set();
  for(const row of value.components) {
    if(!row || !COMPONENTS.some((c)=>c.id===row.id) || ids.has(row.id) || !STATES.has(row.state)) throw new TypeError("Компонент неизвестен, повторяется или имеет недопустимое состояние.");
    ids.add(row.id);
    for(const field of ["risk_score","readiness_percent"]) if(row[field]!==undefined && (!Number.isInteger(row[field]) || row[field]<0 || row[field]>100)) throw new TypeError("Оценка компонента должна быть числом 0–100.");
  }
  for(const row of value.risks) {
    if(!row || typeof row.id!=="string" || typeof row.title!=="string" || !row.title
        || !LEVELS.has(row.severity) || (row.component_id!==undefined && !COMPONENTS.some((item)=>item.id===row.component_id))) {
      throw new TypeError("Некорректная запись прогноза риска.");
    }
    for(const field of ["score","confidence_percent","probability_percent"]) if(row[field]!==undefined && (!Number.isInteger(row[field]) || row[field]<0 || row[field]>100)) throw new TypeError("Значение прогноза должно быть числом 0–100.");
  }
  for(const row of value.improvements) {
    if(!row || typeof row.id!=="string" || !row.id || typeof row.title!=="string"
        || (row.component_id!==undefined && !COMPONENTS.some((item)=>item.id===row.component_id))) {
      throw new TypeError("Некорректная запись очереди улучшений.");
    }
  }
  const available=value.updates.available;
  if(available && (!sha(available.source_sha) || !/^[0-9a-f]{64}$/i.test(available.artifact_sha256||""))) throw new TypeError("Кандидат обновления имеет некорректные SHA.");
  if(value.updates.channels!==undefined && (!Array.isArray(value.updates.channels) || value.updates.channels.length>12 || value.updates.channels.some((x)=>typeof x!=="string"||!x))) throw new TypeError("Некорректный список каналов.");
  return value;
}

function apiUrl(path) {
  const base = new URL(window.DAK_MOONTREACH_API_BASE || "/api/moontreach/v1", window.location.href);
  if(base.origin!==window.location.origin || base.username || base.password || !base.pathname.startsWith("/")) throw new Error("MoonTreach API должен использовать origin Mora.");
  return new URL(path.replace(/^\/+/, ""),base.href.endsWith("/")?base.href:base.href+"/");
}

function publishOverview() {
  const view = {
    snapshot: OVERVIEW_FEED.snapshot,
    error: OVERVIEW_FEED.error,
    loading: Boolean(OVERVIEW_FEED.pending)
  };
  for (const listener of [...OVERVIEW_FEED.listeners]) {
    try {
      listener(view);
    } catch (error) {
      console.error("MoonTreach overview subscriber failed:", error);
    }
  }
}

function requestOverview() {
  if (OVERVIEW_FEED.pending) return OVERVIEW_FEED.pending;
  const pending = (async () => {
    try {
      const response = await fetch(apiUrl("overview"), {
        method: "GET",
        cache: "no-store",
        credentials: "same-origin",
        headers: { Accept: "application/json" }
      });
      if (!response.ok) throw new Error("DAK Host ответил HTTP " + response.status + ".");
      const snapshot = validateOverview(await response.json());
      OVERVIEW_FEED.snapshot = snapshot;
      OVERVIEW_FEED.error = "";
      return snapshot;
    } catch (error) {
      OVERVIEW_FEED.snapshot = null;
      OVERVIEW_FEED.error = error?.message || "Не удалось получить состояние DAK Host.";
      throw error;
    } finally {
      OVERVIEW_FEED.pending = null;
      publishOverview();
    }
  })();
  OVERVIEW_FEED.pending = pending;
  publishOverview();
  return pending;
}

function startOverviewFeed() {
  if (OVERVIEW_FEED.timer !== null) return;
  void requestOverview().catch(() => {});
  OVERVIEW_FEED.timer = window.setInterval(() => {
    if (OVERVIEW_FEED.listeners.size) void requestOverview().catch(() => {});
  }, POLL_MS);
}

function subscribeOverview(listener) {
  if (typeof listener !== "function") throw new TypeError("MoonTreach subscriber должен быть функцией.");
  OVERVIEW_FEED.listeners.add(listener);
  listener({
    snapshot: OVERVIEW_FEED.snapshot,
    error: OVERVIEW_FEED.error,
    loading: Boolean(OVERVIEW_FEED.pending)
  });
  startOverviewFeed();
  return () => {
    if (!OVERVIEW_FEED.listeners.delete(listener)) return;
    if (OVERVIEW_FEED.listeners.size === 0 && OVERVIEW_FEED.timer !== null) {
      window.clearInterval(OVERVIEW_FEED.timer);
      OVERVIEW_FEED.timer = null;
    }
  };
}

const PULSE_LABELS = {
  healthy: "ВСЁ В НОРМЕ",
  degraded: "ЕСТЬ ПРЕДУПРЕЖДЕНИЯ",
  critical: "ТРЕБУЕТ ВНИМАНИЯ",
  unknown: "НЕТ ОЦЕНКИ"
};

function countLabel(value, singular, paucal, plural) {
  const lastTwo = value % 100;
  const last = value % 10;
  const word = lastTwo >= 11 && lastTwo <= 14
    ? plural
    : last === 1
      ? singular
      : last >= 2 && last <= 4
        ? paucal
        : plural;
  return value + " " + word;
}

export function pulseStatus(snapshot, error = "") {
  if (snapshot?.source?.connected !== true || snapshot?.source?.runtime !== "native-host") {
    return {
      state: "unknown",
      label: "НЕТ СИГНАЛА",
      detail: error ? "Host недоступен" : "Ожидание Host",
      score: "—",
      title: error ? "Нет подтверждённой телеметрии DAK Host: " + error : "Ожидание подтверждённой телеметрии нативного DAK Host."
    };
  }

  const overall = Object.prototype.hasOwnProperty.call(PULSE_LABELS, snapshot.system?.overall_state)
    ? snapshot.system.overall_state
    : "unknown";
  const components = Array.isArray(snapshot.components) ? snapshot.components : [];
  const critical = components.filter((row) => row.state === "critical").length;
  const degraded = components.filter((row) => row.state === "degraded").length;
  const score = Number.isInteger(snapshot.system?.health_score)
    && snapshot.system.health_score >= 0
    && snapshot.system.health_score <= 100
      ? snapshot.system.health_score + "%"
      : "—";
  const detail = critical
    ? countLabel(critical, "критический узел", "критических узла", "критических узлов")
    : degraded
      ? countLabel(degraded, "предупреждение", "предупреждения", "предупреждений")
      : countLabel(components.length, "узел в снимке", "узла в снимке", "узлов в снимке");

  return {
    state: overall,
    label: PULSE_LABELS[overall],
    detail: "HOST ONLINE · " + detail,
    score,
    title: PULSE_LABELS[overall] + ". " + detail + ". Снимок: " + time(snapshot.observed_at) + "."
  };
}

function has(snapshot,name) { return snapshot?.source?.capabilities?.includes(name)===true; }
function time(value) { return dateOK(value)?new Date(value).toLocaleString("ru-RU",{day:"2-digit",month:"short",hour:"2-digit",minute:"2-digit"}):"Нет данных"; }
function stateOf(component,snapshot) { return snapshot?.components?.find((r)=>r.id===component.id)||{id:component.id,state:"unknown",details:"Ожидание подтверждённой телеметрии."}; }

const COMPONENT_IDS = new Set(COMPONENTS.map((component)=>component.id));
const ADAPTER_LABELS = {
  "not-verified":"Нативная связь не подтверждена",
  "contract-verified":"Контракт проверен",
  "host-connected":"Host подключён",
  "health-checked":"Проверка здоровья пройдена"
};

export function validateFabricCatalog(catalog,sourceRegistry) {
  if(!catalog || typeof catalog!=="object" || Array.isArray(catalog)
      || catalog.schema!=="dak.system-fabric.catalog.v1" || catalog.version!==1) {
    throw new TypeError("Неподдерживаемый каталог System Fabric.");
  }
  if(!sourceRegistry || sourceRegistry.schema!=="dak.source-portfolio.v4"
      || sourceRegistry.version!==4
      || sourceRegistry.materialization!=="git-archive-to-ordinary-files"
      || !Array.isArray(sourceRegistry.repositories)) {
    throw new TypeError("Не подтверждён исходный реестр федерации DAK.");
  }
  if(!Array.isArray(catalog.modules) || catalog.modules.length!==8
      || sourceRegistry.repositories.length!==8) {
    throw new TypeError("System Fabric должен сопоставлять все восемь проектов source portfolio.");
  }
  const sourceById=new Map();
  for(const repository of sourceRegistry.repositories) {
    if(!repository || typeof repository.id!=="string" || sourceById.has(repository.id)
        || typeof repository.repository!=="string" || !/^Ivan-VHS\/[A-Za-z0-9._-]+$/.test(repository.repository)
        || typeof repository.url!=="string" || repository.url!==("https://github.com/"+repository.repository+".git")
        || typeof repository.path!=="string" || !repository.path.startsWith("source-portfolio/")
        || !sha(repository.pinned_commit) || typeof repository.license!=="string"
        || typeof repository.responsibility!=="string" || typeof repository.runtime_boundary!=="string") {
      throw new TypeError("Исходный реестр содержит некорректный или повторяющийся проект.");
    }
    sourceById.set(repository.id,repository);
  }
  const seen=new Set();
  for(const module of catalog.modules) {
    if(!module || typeof module.id!=="string" || seen.has(module.id) || !sourceById.has(module.id)) {
      throw new TypeError("Модуль System Fabric отсутствует в pinned source registry или повторяется.");
    }
    seen.add(module.id);
    if(module.adapter_status!=="not-verified"
        || module.execution_policy!=="explicit-user-action" || module.auto_execute!==false
        || !Array.isArray(module.targets) || module.targets.length<1 || module.targets.length>8) {
      throw new TypeError("Нарушена политика исполнения или отсутствует карта интеграции модуля.");
    }
    const targetIds=new Set();
    for(const target of module.targets) {
      if(!target || !COMPONENT_IDS.has(target.component_id) || targetIds.has(target.component_id)
          || typeof target.purpose!=="string" || target.purpose.length<8 || target.purpose.length>240) {
        throw new TypeError("System Fabric ссылается на неизвестный слой или некорректную цель.");
      }
      targetIds.add(target.component_id);
    }
  }
  if(seen.size!==sourceById.size) throw new TypeError("Не все проекты исходного портфеля представлены в System Fabric.");
  return catalog;
}

export function renderFabricCatalog(catalog,sourceRegistry,selectedId,error="") {
  if(error) return '<section class="mt-fabric"><div class="mt-empty"><strong>Каталог модулей не загружен</strong><p>'+esc(error)+'</p></div></section>';
  try { validateFabricCatalog(catalog,sourceRegistry); }
  catch(problem) { return '<section class="mt-fabric"><div class="mt-empty"><strong>Каталог System Fabric не прошёл проверку</strong><p>'+esc(problem.message)+'</p></div></section>'; }

  const sourceById=new Map(sourceRegistry.repositories.map((repository)=>[repository.id,repository]));
  const modules=catalog.modules.map((module)=>({...sourceById.get(module.id),...module}));
  const selected=modules.find((module)=>module.id===selectedId)||modules[0];
  const adapterCount=modules.filter((module)=>module.adapter_status!=="not-verified").length;
  const cards=modules.map((module)=>{
    const repository=sourceById.get(module.id);
    const active=module.id===selected.id;
    const targets=module.targets.map((target)=>{
      const component=COMPONENTS.find((item)=>item.id===target.component_id);
      return '<span class="mt-fabric-target">'+esc(component?.name||target.component_id)+'</span>';
    }).join("");
    return '<article class="mt-fabric-card-wrap"><button class="mt-fabric-card'+(active?" selected":"")+'" data-module="'+esc(module.id)+'" aria-pressed="'+active+'">'
      +'<span class="mt-fabric-card-top"><span class="mt-fabric-domain">'+esc(repository.domain.replace(/-/g," "))+'</span><span class="mt-fabric-index">'+esc(module.id.toUpperCase())+'</span></span>'
      +'<strong>'+esc(module.id==="ventusample"?"VentuSample":repository.repository.split("/")[1])+'</strong>'
      +'<span class="mt-fabric-responsibility">'+esc(repository.responsibility)+'</span>'
      +'<span class="mt-fabric-targets"><span>Целевые слои</span>'+targets+'</span>'
      +'<span class="mt-fabric-statuses"><span class="mt-fabric-source">SOURCE · PRESENT</span><span class="mt-fabric-adapter">'+esc(ADAPTER_LABELS[module.adapter_status])+'</span></span>'
      +'</button><a class="mt-fabric-repo-link" href="'+esc(repository.url.replace(/\.git$/,"")+"/tree/"+repository.pinned_commit)+'" target="_blank" rel="noopener noreferrer">Исходный проект ↗</a></article>';
  }).join("");
  const selectedTargets=selected.targets.map((target)=>{
    const component=COMPONENTS.find((item)=>item.id===target.component_id);
    return '<article class="mt-fabric-route"><span class="mt-fabric-route-node">'+esc(component?.name||target.component_id)+'</span><p>'+esc(target.purpose)+'</p></article>';
  }).join("");
  const repoUrl=selected.url.replace(/\.git$/,"");
  return '<section class="mt-fabric">'
    +'<header class="mt-fabric-intro"><div><span class="mt-eyebrow">DAK / SYSTEM FABRIC</span><h2>Восемь проектов.<br><em>Одна система связей.</em></h2><p>Единый индекс исходников, владельцев, границ исполнения и целевых слоёв DAK. Проекты сохраняют собственные границы и подключаются через явные адаптеры.</p></div>'
    +'<div class="mt-fabric-total"><strong>'+modules.length+'</strong><span>PROJECTS<br>INDEXED</span><small>'+adapterCount+' / '+modules.length+' связей подтверждено</small></div></header>'
    +'<div class="mt-fabric-truth"><strong>Как читать карту</strong><span>Исходники материализованы в DAK. Пунктирные маршруты — целевые точки интеграции, а не доказательство активного runtime-соединения. Автоматический запуск импортированных проектов запрещён.</span></div>'
    +'<div class="mt-fabric-layout"><div class="mt-fabric-grid" aria-label="Проекты федерации">'+cards+'</div>'
    +'<aside class="mt-fabric-detail"><span class="mt-eyebrow">MODULE RECORD</span><div class="mt-fabric-detail-heading"><h3>'+esc(selected.repository.split("/")[1])+'</h3><span class="mt-fabric-adapter">'+esc(ADAPTER_LABELS[selected.adapter_status])+'</span></div>'
    +'<p>'+esc(selected.responsibility)+'</p><dl><div><dt>Источник</dt><dd><a href="'+esc(repoUrl)+'" target="_blank" rel="noopener noreferrer">'+esc(selected.repository)+'</a></dd></div>'
    +'<div><dt>Путь в DAK</dt><dd><code>'+esc(selected.path)+'</code></dd></div><div><dt>Закреплённый commit</dt><dd><code>'+esc(selected.pinned_commit)+'</code></dd></div>'
    +'<div><dt>Лицензия</dt><dd>'+esc(selected.license)+'</dd></div><div><dt>Сборка</dt><dd>'+esc(selected.build_system)+'</dd></div></dl>'
    +'<div class="mt-fabric-boundary"><span class="mt-eyebrow">EXECUTION BOUNDARY</span><p>'+esc(selected.runtime_boundary)+'</p><span>Запуск: только отдельным действием пользователя · auto_execute=false</span></div>'
    +'<div class="mt-fabric-routes"><span class="mt-eyebrow">TARGET INTEGRATION ROUTES</span>'+selectedTargets+'</div>'
    +'<a class="mt-button secondary mt-fabric-open" href="'+esc(repoUrl+"/tree/"+selected.pinned_commit)+'" target="_blank" rel="noopener noreferrer">Открыть закреплённый исходник ↗</a></aside></div>'
    +'<footer class="mt-fabric-source">Metadata source: '+esc(catalog.source_registry)+' · pinned upstream commits remain authoritative in federation/repositories.v4.json.</footer></section>';
}

function edgesHtml() {
  const parts=[];
  for(const component of COMPONENTS) {
    const end=POSITIONS[component.id];
    for(const dep of component.depends) {
      const start=POSITIONS[dep],sx=start[0]+190,sy=start[1]+37,ex=end[0],ey=end[1]+37,mx=Math.round((sx+ex)/2);
      parts.push('<path d="M '+sx+' '+sy+' C '+mx+' '+sy+', '+mx+' '+ey+', '+ex+' '+ey+'" marker-end="url(#mt-arrow)"></path>');
    }
  }
  return parts.join("");
}
function nodesHtml(snapshot,selected) {
  return COMPONENTS.map((component)=>{
    const row=stateOf(component,snapshot),s=STATES.has(row.state)?row.state:"unknown",pos=POSITIONS[component.id],x=pos[0],y=pos[1];
    const readiness=Number.isInteger(row.readiness_percent)?'<text class="mt-node-score" x="'+(x+176)+'" y="'+(y+48)+'" text-anchor="end">'+row.readiness_percent+'%</text>':"";
    return '<g class="mt-node '+s+(selected===component.id?' selected':'')+'" data-component="'+component.id+'" role="button" tabindex="0" aria-label="'+esc(component.name)+': '+esc(STATUS[s])+'"><rect x="'+x+'" y="'+y+'" width="190" height="74" rx="12"></rect><circle cx="'+(x+17)+'" cy="'+(y+18)+'" r="5"></circle><text class="mt-node-name" x="'+(x+31)+'" y="'+(y+23)+'">'+esc(component.name)+'</text><text class="mt-node-layer" x="'+(x+15)+'" y="'+(y+48)+'">'+esc(component.layer)+'</text>'+readiness+'<text class="mt-node-state" x="'+(x+15)+'" y="'+(y+65)+'">'+esc(STATUS[s])+'</text></g>';
  }).join("");
}
function mapHtml(snapshot,selected) {
  return '<div class="mt-map-scroll"><svg class="mt-system-map" viewBox="0 0 1040 680" role="group" aria-label="Граф компонентов DAK"><defs><marker id="mt-arrow" viewBox="0 0 10 10" refX="8" refY="5" markerWidth="6" markerHeight="6" orient="auto"><path d="M0 0L10 5L0 10Z"></path></marker></defs><g class="mt-map-edges">'+edgesHtml()+'</g>'+nodesHtml(snapshot,selected)+'</svg></div>';
}
function detailHtml(id,snapshot) {
  const component=COMPONENTS.find((c)=>c.id===id);
  if(!component) return '<div class="mt-empty">Выберите узел карты, чтобы посмотреть его зависимости и evidence.</div>';
  const row=stateOf(component,snapshot),s=STATES.has(row.state)?row.state:"unknown";
  const deps=component.depends.length?component.depends.map((d)=>COMPONENTS.find((c)=>c.id===d)?.name||d).join(" · "):"Нет входящих зависимостей.";
  const evidence=Array.isArray(row.evidence)?row.evidence.slice(0,8):[];
  return '<section class="mt-detail"><div class="mt-detail-top"><span class="mt-eyebrow">'+esc(component.layer)+'</span><span class="mt-state '+s+'">'+esc(STATUS[s])+'</span></div><h3>'+esc(component.name)+'</h3><dl><div><dt>Зависит от</dt><dd>'+esc(deps)+'</dd></div><div><dt>Последняя проверка</dt><dd>'+esc(time(row.last_check))+'</dd></div><div><dt>Риск</dt><dd>'+(Number.isInteger(row.risk_score)?row.risk_score+"/100":"Не оценён")+'</dd></div></dl>'+(row.details?'<p>'+esc(row.details)+'</p>':"")+(evidence.length?'<div class="mt-evidence"><strong>Evidence</strong>'+evidence.map((e)=>'<span>'+esc(typeof e==="string"?e:e.label||e.url||"Evidence")+'</span>').join("")+'</div>':'<div class="mt-data-note">Проверяемые доказательства не предоставлены.</div>')+'</section>';
}
function risksHtml(snapshot) {
  if(!snapshot?.source?.connected) return '<div class="mt-empty"><strong>Прогноз недоступен</strong><p>Нет нативной телеметрии DAK Host. Вероятности отказов не моделируются на пустых данных.</p></div>';
  const rows=snapshot.risks||[];
  if(!rows.length) return '<div class="mt-empty"><strong>Нет зарегистрированных сигналов</strong><p>Отсутствие записей не означает доказанную безотказность системы.</p></div>';
  return '<div class="mt-risk-list">'+rows.map((r)=>{
    const s=LEVELS.has(r.severity)?r.severity:"unknown",signals=Array.isArray(r.signals)?r.signals.slice(0,6):[];
    return '<article class="mt-risk-card '+s+'"><div class="mt-card-top"><span class="mt-severity '+s+'">'+esc(SEVERITY[s])+'</span><span>'+esc(r.horizon||"Горизонт не указан")+'</span></div><h3>'+esc(r.title||r.id)+'</h3><p>'+esc(r.summary||"Описание не предоставлено.")+'</p><div class="mt-risk-meta"><span>Риск '+(Number.isInteger(r.score)?r.score+"/100":"не оценён")+'</span><span>Уверенность '+(Number.isInteger(r.confidence_percent)?r.confidence_percent+"%":"нет данных")+'</span><span>Вероятность '+(Number.isInteger(r.probability_percent)?r.probability_percent+"%":"не рассчитана")+'</span></div>'+(signals.length?'<div class="mt-signal-list">'+signals.map((x)=>'<span>'+esc(x)+'</span>').join("")+'</div>':'<div class="mt-data-note">Сигналы не перечислены.</div>')+'<small>'+esc(r.component_id||"Системный риск")+' · '+esc(time(r.observed_at))+'</small></article>';
  }).join("")+'</div>';
}
function improvementsHtml(snapshot) {
  if(!snapshot?.source?.connected) return '<div class="mt-empty"><strong>Очередь не подключена</strong><p>Задачи появятся после синхронизации с MoonTreach Host.</p></div>';
  const rows=snapshot.improvements||[];
  if(!rows.length) return '<div class="mt-empty"><strong>Очередь пуста</strong><p>В текущем снимке нет предложений к реализации.</p></div>';
  return '<div class="mt-improvement-list">'+rows.map((r)=>{
    const priority=["critical","high","normal","low"].includes(r.priority)?r.priority:"normal";
    const tests=Array.isArray(r.selected_tests)?r.selected_tests.slice(0,6):[];
    const blockers=Array.isArray(r.blocked_by)?r.blocked_by.slice(0,5):[];
    return '<article class="mt-improvement-card"><div class="mt-card-top"><span class="mt-priority '+priority+'">'+esc(priority.toUpperCase())+'</span><span>'+esc(r.state||"без статуса")+'</span></div><h3>'+esc(r.title||r.id)+'</h3><p>'+esc(r.summary||"Описание не предоставлено.")+'</p><div class="mt-improvement-footer"><span>'+esc(r.component_id||"Компонент не указан")+'</span><span>'+esc(r.source||"MoonTreach")+'</span></div>'+(tests.length?'<div class="mt-test-chips">'+tests.map((x)=>'<code>'+esc(x)+'</code>').join("")+'</div>':"")+(blockers.length?'<div class="mt-blocker">Блокирует: '+blockers.map(esc).join(" · ")+'</div>':"")+'</article>';
  }).join("")+'</div>';
}
function evidenceRow(label,value) {
  const s=value===true?"passed":value===false?"failed":"unknown";
  return '<div class="mt-evidence-row"><span>'+esc(label)+'</span><strong class="'+s+'">'+(s==="passed"?"Подтверждено":s==="failed"?"Не пройдено":"Нет данных")+'</strong></div>';
}
function updatesHtml(snapshot) {
  if(!snapshot?.source?.connected) return '<div class="mt-empty"><strong>Нативный механизм обновлений не подключён</strong><p>Канал, подпись, staging и rollback станут доступны после подключения DAK Host. Ветки и PR не являются установочными пакетами.</p></div>';
  const u=snapshot.updates||{},a=u.available||null,channels=Array.isArray(u.channels)?u.channels:[];
  const stage=Boolean(a&&a.signature_verified===true&&a.provenance_verified===true&&a.target_profile_verified===true&&has(snapshot,"updates.stage"));
  const activate=u.staged===true&&has(snapshot,"updates.activate");
  const rollback=u.rollback_ready===true&&has(snapshot,"updates.rollback");
  const digest=a?.artifact_sha256||"";
  const channelOptions=channels.map((x)=>'<option value="'+esc(x)+'" '+(x===u.channel?"selected":"")+'>'+esc(x)+'</option>').join("")
    +(channels.length?"":'<option selected>'+esc(u.channel||"unknown")+'</option>');
  const channelCard='<section class="mt-update-card"><div class="mt-card-top"><span class="mt-eyebrow">UPDATE CHANNEL</span><span class="mt-state '+(u.paused?"degraded":"healthy")+'">'+(u.paused?"Приостановлено":"Активен")+'</span></div><h3>Канал обновлений</h3><p>Выбор канала меняет предпочтение получения пакетов, а не устанавливает обновление.</p><label class="mt-field-label" for="mt-update-channel">Текущий канал</label><div class="mt-channel-row"><select id="mt-update-channel" '+(has(snapshot,"updates.select_channel")?"":"disabled")+'>'+channelOptions+'</select><button class="mt-button secondary" data-action="select-channel" '+(has(snapshot,"updates.select_channel")?"":"disabled")+'>Сохранить</button></div><small>'+channels.map(esc).join(" · ")+'</small></section>';
  const releaseCard='<section class="mt-update-card"><div class="mt-card-top"><span class="mt-eyebrow">SIGNED RELEASE</span><span class="mt-state '+(a?"degraded":"unknown")+'">'+(a?"Кандидат найден":"Нет кандидата")+'</span></div><h3>'+esc(a?.version||"Нет доступной сборки")+'</h3><p>'+esc(a?.release_notes||"Release notes не предоставлены.")+'</p><dl class="mt-update-facts"><div><dt>Source SHA</dt><dd><code>'+esc(a?.source_sha||"—")+'</code></dd></div><div><dt>SHA-256</dt><dd><code>'+esc(digest?digest.slice(0,16)+"…"+digest.slice(-12):"—")+'</code></dd></div><div><dt>Профиль</dt><dd>'+esc(a?.target_profile||"Не указан")+'</dd></div><div><dt>Staging</dt><dd>'+(u.staged===true?"Неактивный слот":"Не staged")+'</dd></div></dl><div class="mt-evidence-checks">'+evidenceRow("Подпись",a?.signature_verified)+evidenceRow("Provenance",a?.provenance_verified)+evidenceRow("Target profile",a?.target_profile_verified)+evidenceRow("QEMU boot",a?.qemu_boot_passed)+evidenceRow("Rollback test",a?.rollback_test_passed)+'</div><div class="mt-update-actions"><button class="mt-button" data-action="stage" '+(stage?"":"disabled")+'>Проверить и подготовить</button><button class="mt-button secondary" data-action="activate" '+(activate?"":"disabled")+'>Подготовить переключение</button><button class="mt-button danger" data-action="rollback" '+(rollback?"":"disabled")+'>Запросить откат</button></div><p class="mt-update-footnote">Активация не перезагружает устройство. Reboot остаётся отдельным действием пользователя.</p></section>';
  return '<div class="mt-update-layout">'+channelCard+releaseCard+'</div>';
}

function overviewHtml(snapshot,state) {
  const connected=Boolean(snapshot?.source?.connected),rows=COMPONENTS.map((c)=>stateOf(c,snapshot));
  const count=(s)=>rows.filter((r)=>r.state===s).length,risks=snapshot?.risks||[],queue=snapshot?.improvements||[],system=snapshot?.system||{};
  return '<section class="mt-hero"><div><span class="mt-eyebrow">DAK / MORA / SYSTEM INTELLIGENCE</span><h2>Состояние всей системы.<br><em>В одном месте.</em></h2><p>Архитектура, диагностика, очередь улучшений и безопасная доставка DAK OS.</p><div class="mt-source-line"><i class="mt-live-dot '+(connected?"connected":"")+'"></i>'+(connected?"Нативный Host подключён":"Ожидается нативный DAK Host")+' · '+(connected?esc(time(snapshot.observed_at)):"Телеметрия отсутствует")+'</div></div><div class="mt-health-orbit '+(connected?"connected":"offline")+'"><span>'+(connected&&Number.isInteger(system.health_score)?system.health_score+"%":"—")+'</span><small>'+(connected?esc(system.overall_state||"Состояние не классифицировано"):"НЕТ ДАННЫХ ХОСТА")+'</small></div></section>'
  +(connected?"":'<aside class="mt-not-connected"><strong>Архитектурная карта доступна · телеметрия ещё нет</strong><p>Узлы перечислены по контракту. Реальные состояния, прогнозы и контроль обновлений не имитируются. Требуется локальный endpoint DAK Host.</p><span>API: '+esc(state.apiLabel)+'</span></aside>')
  +'<section class="mt-stat-grid"><article><span>Компоненты</span><strong>'+(connected?count("healthy")+" / "+COMPONENTS.length:"—")+'</strong><small>'+(connected?count("degraded")+" требуют внимания · "+count("critical")+" критических":"Статусы неизвестны")+'</small></article><article><span>Прогнозы риска</span><strong>'+(connected?risks.length:"—")+'</strong><small>'+(connected?risks.filter((r)=>r.severity==="critical"||r.severity==="high").length+" высокого приоритета":"Нет сигнальных данных")+'</small></article><article><span>Очередь улучшений</span><strong>'+(connected?queue.length:"—")+'</strong><small>'+(connected?queue.filter((r)=>r.state==="blocked").length+" заблокировано":"Нет источника")+'</small></article><article><span>Канал обновлений</span><strong>'+(connected?esc(snapshot.updates?.channel||"—"):"—")+'</strong><small>'+(connected?(snapshot.updates?.available?.version?"Кандидат "+esc(snapshot.updates.available.version):"Нет кандидата"):"Host недоступен")+'</small></article><article><span>Проекты экосистемы</span><strong>'+(state.catalog?.modules?.length??"—")+'</strong><small>Закреплённые исходники · без автозапуска</small><button class="mt-button secondary" data-tab="federation">Открыть карту →</button></article></section>'
  +'<div class="mt-section-heading"><div><span class="mt-eyebrow">SYSTEM TOPOLOGY</span><h3>Живая карта DAK</h3></div><span class="mt-section-note">13 компонентов · граф зависимостей</span></div>'+mapHtml(snapshot,state.selectedComponent)+detailHtml(state.selectedComponent,snapshot)
  +'<div class="mt-overview-bottom"><section class="mt-mini-panel"><span class="mt-eyebrow">RISK RADAR</span><h3>Ближайшие сигналы</h3>'+(connected&&risks.length?risks.slice(0,3).map((r)=>'<p><b class="mt-severity-dot '+severityClass(r.severity)+'"></b>'+esc(r.title||r.id)+' <small>'+esc(SEVERITY[severityClass(r.severity)])+'</small></p>').join(""):'<p class="mt-muted">Нет подтверждённых прогнозов от Host.</p>')+'</section><section class="mt-mini-panel"><span class="mt-eyebrow">DELIVERY PIPELINE</span><h3>Обновления</h3><p>'+(connected?(snapshot.updates?.staged?"Пакет подготовлен в неактивном слоте.":"Ожидание проверенного подписанного пакета."):"Статус pipeline не подключён.")+'</p><button class="mt-button secondary" data-tab="updates">Открыть управление →</button></section></div>';
}
function paint(target,state) {
  const tabs=[["overview","Обзор"],["components","Карта ОС"],["fabric","System Fabric"],["risks","Прогноз отказов"],["improvements","Улучшения"],["updates","Обновления"]];
  const body=state.tab==="overview"?overviewHtml(state.snapshot,state):state.tab==="components"
    ?'<div class="mt-section-heading"><div><span class="mt-eyebrow">DEPENDENCY INTELLIGENCE</span><h3>Архитектурная карта</h3><p>Выберите узел для просмотра зависимостей и evidence.</p></div></div>'+mapHtml(state.snapshot,state.selectedComponent)+detailHtml(state.selectedComponent,state.snapshot)
    :state.tab==="fabric"?renderSystemFabric(state.fabric,{loading:state.fabricLoading,error:state.fabricError,loadedAt:state.fabricLoadedAt})
    :state.tab==="risks"?'<div class="mt-section-heading"><div><span class="mt-eyebrow">FAILURE FORECAST</span><h3>Прогноз отказов</h3><p>Только измеримые сигналы от DAK Host.</p></div></div>'+risksHtml(state.snapshot)
    :state.tab==="improvements"?'<div class="mt-section-heading"><div><span class="mt-eyebrow">SYSTEM EVOLUTION</span><h3>Очередь улучшений</h3><p>Приоритеты MoonTreach, тесты и блокирующие зависимости.</p></div></div>'+improvementsHtml(state.snapshot)
    :state.tab==="federation"?renderFabricCatalog(state.catalog,state.sourceRegistry,state.selectedModule,state.catalogError)
    :'<div class="mt-section-heading"><div><span class="mt-eyebrow">UPDATE CONTROL</span><h3>Управление обновлениями</h3><p>Канал, подписанный кандидат, staging и подготовка переключения.</p></div></div>'+updatesHtml(state.snapshot);
  target.innerHTML='<section class="mt-center" aria-label="MoonTreach System Intelligence Center"><header class="mt-header"><div class="mt-brand-lockup"><span class="mt-brand-mark">M</span><span><b>MoonTreach</b><small>SYSTEM INTELLIGENCE CENTER</small></span></div><div class="mt-header-actions"><span class="mt-connection '+(state.snapshot?.source?.connected?"connected":"offline")+'">'+(state.snapshot?.source?.connected?"HOST ONLINE":"HOST DISCONNECTED")+'</span><button class="mt-button secondary" data-action="refresh" '+(state.loading?"disabled":"")+'>'+(state.loading?"Обновление…":"↻ Обновить")+'</button></div></header><nav class="mt-tabs" aria-label="Разделы">'+tabs.map((t)=>'<button data-tab="'+t[0]+'" class="'+(state.tab===t[0]?"active":"")+'" aria-pressed="'+(state.tab===t[0])+'">'+t[1]+'</button>').join("")+'</nav>'+(state.tab!=="fabric"&&state.error?'<aside class="mt-error" role="status"><strong>Снимок Host недоступен</strong><span>'+esc(state.error)+'</span></aside>':"")+body+'<footer class="mt-footer"><span>DAK / MORA / MOONTREACH</span><span>'+(state.snapshot?.source?.connected?"Нативный Host":"Телеметрия не подключена")+' · автообновление 30 сек.</span></footer></section>';
}
export function mount(target,options={}) {
  if(!(target instanceof Element)) throw new TypeError("MoonTreach требует DOM-элемент.");
  ACTIVE.get(target)?.dispose();
  const state={tab:"overview",selectedComponent:"kernel",snapshot:null,loading:false,error:"",runningAction:false,fabric:null,fabricLoading:false,fabricError:"",fabricLoadedAt:"",apiLabel:window.DAK_MOONTREACH_API_BASE||"/api/moontreach/v1"};
  let disposed=false,timer=null,abort=null,requestId=0;
  const render=()=>{if(!disposed&&target.isConnected)paint(target,state);};
  const loadCatalog=async()=>{
    try{
      const [catalogResponse,sourceResponse]=await Promise.all([
        fetch(new URL("./federation-catalog.v1.json",import.meta.url),{cache:"no-store",credentials:"same-origin",headers:{Accept:"application/json"}}),
        fetch(new URL("../federation/repositories.v4.json",import.meta.url),{cache:"no-store",credentials:"same-origin",headers:{Accept:"application/json"}})
      ]);
      if(!catalogResponse.ok||!sourceResponse.ok) throw new Error("Не удалось прочитать каталог модулей или pinned source registry.");
      const [catalog,sourceRegistry]=await Promise.all([catalogResponse.json(),sourceResponse.json()]);
      validateFabricCatalog(catalog,sourceRegistry);
      if(disposed)return;
      state.catalog=catalog;state.sourceRegistry=sourceRegistry;state.catalogError="";
    }catch(error){
      if(!disposed)state.catalogError=error.message||"Не удалось загрузить карту федерации.";
    }finally{render();}
  };
  const refresh=async()=>{
    if(disposed||state.loading)return;
    state.loading=true;state.error="";render();abort?.abort();abort=new AbortController();const current=++requestId;
    try{
      const response=await fetch(apiUrl("overview"),{method:"GET",cache:"no-store",credentials:"same-origin",headers:{Accept:"application/json"},signal:abort.signal});
      if(!response.ok)throw new Error("DAK Host ответил HTTP "+response.status+".");
      const payload=validateOverview(await response.json());
      if(disposed||current!==requestId)return;
      state.snapshot=payload;state.error="";
    }catch(error){if(error?.name!=="AbortError"&&!disposed){state.snapshot=null;state.error=error.message||"Не удалось получить состояние DAK Host.";}}
    finally{if(!disposed&&current===requestId){state.loading=false;render();}}
  };
  const refreshFabric=async()=>{
    if(disposed||state.fabricLoading)return;
    state.fabricLoading=true;state.fabricError="";state.fabric=null;render();
    try{
      const value=await loadSystemFabric();
      if(disposed)return;
      state.fabric=value;state.fabricLoadedAt=new Date().toISOString();
    }catch(error){if(!disposed)state.fabricError=error.message||"Не удалось загрузить реестры System Fabric."}
    finally{if(!disposed){state.fabricLoading=false;render();}}
  };
  const act=async(action)=>{
    if(state.runningAction||!state.snapshot?.source?.connected)return;
    const snapshot=state.snapshot,u=snapshot.updates||{},a=u.available||{};
    const routes={
      "select-channel":{cap:"updates.select_channel",path:"updates/channel",body:()=>({channel:$("#mt-update-channel",target)?.value}),prompt:"Сменить канал? Это изменит только предпочтение, не установит пакет."},
      stage:{cap:"updates.stage",path:"updates/stage",body:()=>({source_sha:a.source_sha,artifact_sha256:a.artifact_sha256}),prompt:"Подготовить пакет в неактивном слоте? Host должен повторно проверить подпись, provenance, профиль и digest."},
      activate:{cap:"updates.activate",path:"updates/activate",body:()=>({staged_slot:u.staged_slot||null,expected_source_sha:a.source_sha||u.staged_source_sha}),prompt:"Подготовить переключение на staged-слот? Перезагрузка не будет выполняться автоматически."},
      rollback:{cap:"updates.rollback",path:"updates/rollback",body:()=>({reason:"user-requested rollback from Mora System Intelligence Center"}),prompt:"Запросить откат к последнему исправному слоту? Host повторно проверит доступность и безопасность."}
    };
    const spec=routes[action];
    if(!spec||!has(snapshot,spec.cap)){options.notify?.("Действие недоступно: Host не выдал нужную capability.");return;}
    if(!window.confirm(spec.prompt))return;
    const requestBody=spec.body();
    state.runningAction=true;render();
    try{
      const response=await fetch(apiUrl(spec.path),{method:"POST",credentials:"same-origin",cache:"no-store",headers:{"Accept":"application/json","Content-Type":"application/json","X-DAK-User-Action":"confirmed"},body:JSON.stringify(requestBody)});
      const result=await response.json().catch(()=>({}));
      if(!response.ok)throw new Error(result.message||"DAK Host отклонил операцию (HTTP "+response.status+").");
      if(action==="activate"&&result.automatic_reboot===true)throw new Error("Автоматический reboot запрещён; Host нарушил контракт.");
      options.notify?.(result.message||"Host принял запрос.");
      await refresh();
    }catch(error){options.notify?.(error.message||"Операция не выполнена.");}
    finally{state.runningAction=false;render();}
  };
  const click=(event)=>{
    const moduleNode=event.target.closest("[data-module]");
    if(moduleNode&&target.contains(moduleNode)){state.selectedModule=moduleNode.dataset.module;state.tab="federation";render();return;}
    const tab=event.target.closest("[data-tab]");
    if(tab&&target.contains(tab)){state.tab=tab.dataset.tab;render();if(state.tab==="fabric"&&!state.fabric&&!state.fabricLoading)refreshFabric();return;}
    const node=event.target.closest("[data-component]");
    if(node&&target.contains(node)){state.selectedComponent=node.dataset.component;if(state.tab!=="overview"&&state.tab!=="components")state.tab="components";render();return;}
    const button=event.target.closest("[data-action]");
    if(button&&target.contains(button)){button.dataset.action==="refresh"?refresh():button.dataset.action==="refresh-fabric"?refreshFabric():act(button.dataset.action);}
  };
  const key=(event)=>{
    const moduleNode=event.target.closest?.("[data-module]");
    if(moduleNode&&target.contains(moduleNode)&&(event.key==="Enter"||event.key===" ")){event.preventDefault();state.selectedModule=moduleNode.dataset.module;state.tab="federation";render();return;}
    const node=event.target.closest?.("[data-component]");
    if(node&&target.contains(node)&&(event.key==="Enter"||event.key===" ")){event.preventDefault();state.selectedComponent=node.dataset.component;state.tab="components";render();}
  };
  const filterFabric=(event)=>{
    const input=event.target.closest?.("[data-fabric-search]");
    if(!input||!target.contains(input))return;
    const query=input.value.trim().toLocaleLowerCase();
    target.querySelectorAll("[data-fabric-card]").forEach((card)=>{card.hidden=Boolean(query)&&!card.textContent.toLocaleLowerCase().includes(query)});
  };
  target.addEventListener("click",click);target.addEventListener("keydown",key);target.addEventListener("input",filterFabric);
  const dispose=()=>{
    if(disposed)return;disposed=true;if(timer!==null)window.clearInterval(timer);abort?.abort();
    target.removeEventListener("click",click);target.removeEventListener("keydown",key);target.removeEventListener("input",filterFabric);ACTIVE.delete(target);target.replaceChildren();
  };
  ACTIVE.set(target,{dispose});loadCatalog();refresh();timer=window.setInterval(refresh,POLL_MS);return dispose;
}

export function mountSystemPulse(target) {
  if (!(target instanceof Element)) throw new TypeError("Mora System Pulse требует DOM-элемент.");
  PULSE_ACTIVE.get(target)?.();

  target.innerHTML = '<button type="button" class="mora-system-pulse" data-app="System Intelligence Center" data-description="MoonTreach: состояние системы, карта компонентов, риски и обновления" data-state="checking" aria-haspopup="dialog" aria-label="Проверка состояния системы"><span class="mora-pulse-mark" aria-hidden="true"><i></i></span><span class="mora-pulse-copy"><strong data-pulse-label>ПРОВЕРКА</strong><small data-pulse-detail>Связь с DAK Host</small></span><span class="mora-pulse-score" data-pulse-score>—</span></button>';
  const button = target.querySelector(".mora-system-pulse");
  const label = target.querySelector("[data-pulse-label]");
  const detail = target.querySelector("[data-pulse-detail]");
  const score = target.querySelector("[data-pulse-score]");
  let disposed = false;

  const unsubscribe = subscribeOverview(({snapshot,error,loading}) => {
    if (disposed) return;
    const status = pulseStatus(snapshot,error);
    const checking = loading && !snapshot;
    button.dataset.state = checking ? "checking" : status.state;
    label.textContent = checking ? "ПРОВЕРКА" : status.label;
    detail.textContent = checking ? "Связь с DAK Host" : status.detail;
    score.textContent = status.score;
    button.title = status.title;
    button.setAttribute("aria-label", status.title + " Открыть System Intelligence Center.");
  });

  const dispose = () => {
    if (disposed) return;
    disposed = true;
    unsubscribe();
    target.replaceChildren();
    PULSE_ACTIVE.delete(target);
  };
  PULSE_ACTIVE.set(target, dispose);
  return dispose;
}

if (typeof window !== "undefined") {
  window.DAKMoonTreach=Object.freeze({mount,validateOverview,validateFabricCatalog,renderFabricCatalog,componentIds:Object.freeze(COMPONENTS.map((x)=>x.id))});
}
